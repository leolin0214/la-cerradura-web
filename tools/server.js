// node tools/server.js [port]           the game only, as players get it: http://localhost:8080/
// node tools/server.js --admin [port]   the game and the level editor: http://localhost:8080/editor/
// The editor and the requests that change level files exist only with --admin, and then only this machine can
// reach the server. No packages needed. With --admin:
//   GET    /editor/api/levels          { index, levels: { id: level } }
//   PUT    /editor/api/levels/<id>     save a level (checked with the rules first)
//   DELETE /editor/api/levels/<id>     delete a level and its place in the index
//   PUT    /editor/api/index           save the index
const http = require('http'), fs = require('fs'), path = require('path');
const LOCK = require('../js/load.js'), store = require('./store.js');
const args = process.argv.slice(2), admin = args.includes('--admin'), lab = args.includes('--lab');
const root = path.join(__dirname, '..'), port = +args.find((a) => /^\d+$/.test(a)) || +process.env.PORT || 8080;
const reportFile = process.env.REPORT_FILE || path.join(root, lab ? 'lab-reports.jsonl' : 'reports.jsonl');
const labReportIds = lab ? new Map(require('../lab-levels.json').map(({ id }) => [id, 'lab-' + id.toLowerCase()])) : null;
const MAX_REPORT_BYTES = 1024 * 1024;
// what may be read: the game's files, and the editor's with --admin
const open = (url) => (lab && url === '/lab-levels.json') || /^\/(index\.html|style\.css|js\/[\w/-]+\.js|levels\/[\w-]+\.json)$/.test(url) || (admin && /^\/editor\/[\w-]+\.(html|js|css)$/.test(url));
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8', '.css': 'text/css; charset=utf-8', '.json': 'application/json; charset=utf-8', '.svg': 'image/svg+xml', '.png': 'image/png' };
const send = (res, code, body, type) => { res.writeHead(code, { 'Content-Type': type || 'application/json; charset=utf-8', 'Cache-Control': 'no-store' }); res.end(typeof body === 'string' || Buffer.isBuffer(body) ? body : JSON.stringify(body)); };
const body = (req) => new Promise((ok, fail) => {
  let s = '';
  req.on('data', (d) => {
    if (s === null) return;
    s += d;
    if (s.length > 1e6) { s = null; fail(new Error('too large')); }
  });
  req.on('end', () => {
    if (s === null) return;
    try { ok(JSON.parse(s)); } catch { fail(new Error('not JSON')); }
  });
  req.on('error', fail);
});

async function addReport(req, res) {
  if (!req.headers['content-type']?.toLowerCase().startsWith('application/json')) {
    return send(res, 415, { error: 'Content-Type must be application/json' });
  }
  const origin = req.headers.origin;
  if (origin !== undefined) {
    let host;
    try { host = new URL(origin).host; } catch {}
    if (!host || host !== req.headers.host?.toLowerCase()) {
      return send(res, 403, { error: 'cross-origin request rejected' });
    }
  }
  let input;
  try { input = await body(req); } catch (e) { return send(res, 400, { error: e.message }); }
  const isScore = (n, min) => Number.isInteger(n) && n >= min && n <= 10;
  if (!input || typeof input.level !== 'string' || !input.level.trim() || !isScore(input.difficulty, 1) || !isScore(input.interestingness, -10)) {
    return send(res, 400, { error: 'Expected a level string, integer difficulty from 1 to 10, and integer interestingness from -10 to 10.' });
  }
  const { level, difficulty, interestingness } = input, report = { level, difficulty, interestingness };
  if (labReportIds && (!labReportIds.has(level) || labReportIds.get(level) !== input.id)) {
    return send(res, 400, { error: 'Expected a valid lab level and matching id.' });
  }
  for (const key of ['id', 'time', 'at']) if (typeof input[key] === 'string') report[key] = input[key];
  for (const key of ['timeMs', 'moves', 'best']) if (Number.isSafeInteger(input[key]) && input[key] >= 0) report[key] = input[key];
  if (typeof input.solved === 'boolean') report.solved = input.solved;
  const line = JSON.stringify(report) + '\n';
  const size = fs.statSync(reportFile, { throwIfNoEntry: false })?.size ?? 0;
  if (size + Buffer.byteLength(line) > MAX_REPORT_BYTES) return send(res, 413, { error: 'report storage full' });
  fs.appendFileSync(reportFile, line);
  console.log('Report:', JSON.stringify({ level, difficulty, interestingness, time: report.time, moves: report.moves }));
  return send(res, 200, { ok: true, report });
}

function readReports() {
  let lines;
  try { lines = fs.readFileSync(reportFile, 'utf8'); } catch (e) {
    if (e.code === 'ENOENT') return [];
    throw e;
  }
  return lines.split('\n').filter((line) => line.trim()).map((line) => JSON.parse(line));
}

async function api(req, res, parts) {
  if (parts[0] === 'levels' && !parts[1] && req.method === 'GET') {
    const levels = {}; for (const id of store.ids()) levels[id] = store.read(id);
    return send(res, 200, { index: store.index(), levels });
  }
  if (parts[0] === 'levels' && parts[1] && req.method === 'PUT') {
    if (!store.ID.test(parts[1])) throw new Error('A level id is 4 to 16 lower-case letters and digits.');
    const lv = LOCK.plain(await body(req)), v = LOCK.verify(lv);
    if (v.problems.length) throw new Error(v.problems.join(' '));
    lv.best = v.a.moves;
    store.write(parts[1], lv);
    return send(res, 200, { id: parts[1], level: lv });
  }
  if (parts[0] === 'levels' && parts[1] && req.method === 'DELETE') { if (!store.has(parts[1])) throw new Error('no such level'); store.remove(parts[1]); return send(res, 200, { index: store.index() }); }
  if (parts[0] === 'index' && req.method === 'PUT') { store.writeIndex(await body(req)); return send(res, 200, { index: store.index() }); }
  send(res, 404, { error: 'not found' });
}
http.createServer((req, res) => {
  let url = decodeURIComponent(req.url.split('?')[0]);
  if (url === '/api/report' && req.method === 'POST') return addReport(req, res).catch(() => send(res, 500, { error: 'Could not save report.' }));
  if (url === '/api/reports' && req.method === 'GET') {
    try { return send(res, 200, { reports: readReports() }); } catch { return send(res, 500, { error: 'Could not read reports.' }); }
  }
  if (admin && url.startsWith('/editor/api/')) return api(req, res, url.slice(12).split('/')).catch((e) => send(res, 400, { error: e.message }));
  if (admin && url === '/editor') { res.writeHead(302, { Location: '/editor/' }); return res.end(); }
  if (url.endsWith('/')) url += 'index.html';
  const file = path.join(root, url);
  if (req.method !== 'GET' || !open(url) || !fs.existsSync(file)) return send(res, 404, 'Not found', 'text/plain');
  if (lab && url === '/index.html') {
    return send(res, 200, fs.readFileSync(file, 'utf8').replace('<body>', '<body data-lab>'), TYPES['.html']);
  }
  send(res, 200, fs.readFileSync(file), TYPES[path.extname(file)] || 'application/octet-stream');
}).listen(port, admin ? '127.0.0.1' : process.env.HOST || '127.0.0.1', () => console.log(`La Cerradura: http://localhost:${port}/` + (admin ? `   editor: http://localhost:${port}/editor/` : '   (game only; add --admin for the editor)') + '   (Ctrl+C to stop)'));
