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
const args = process.argv.slice(2), admin = args.includes('--admin');
const root = path.join(__dirname, '..'), port = +args.find((a) => /^\d+$/.test(a)) || +process.env.PORT || 8080;
// what may be read: the game's files, and the editor's with --admin
const open = (url) => /^\/(index\.html|style\.css|js\/[\w/-]+\.js|levels\/[\w-]+\.json)$/.test(url) || (admin && /^\/editor\/[\w-]+\.(html|js|css)$/.test(url));
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8', '.css': 'text/css; charset=utf-8', '.json': 'application/json; charset=utf-8', '.svg': 'image/svg+xml', '.png': 'image/png' };
const send = (res, code, body, type) => { res.writeHead(code, { 'Content-Type': type || 'application/json; charset=utf-8', 'Cache-Control': 'no-store' }); res.end(typeof body === 'string' || Buffer.isBuffer(body) ? body : JSON.stringify(body)); };
const body = (req) => new Promise((ok, fail) => { let s = ''; req.on('data', (d) => { s += d; if (s.length > 1e6) fail(new Error('too large')); }); req.on('end', () => { try { ok(JSON.parse(s)); } catch (e) { fail(new Error('not JSON')); } }); });

async function api(req, res, parts) {
  if (parts[0] === 'levels' && !parts[1] && req.method === 'GET') {
    const levels = {}; for (const id of store.ids()) levels[id] = store.read(id);
    return send(res, 200, { index: store.index(), levels });
  }
  if (parts[0] === 'levels' && parts[1] && req.method === 'PUT') {
    if (!store.ID.test(parts[1])) throw new Error('A level id is 4 to 16 lower-case letters and digits.');
    const input = await body(req), v = LOCK.verify(input || {});
    if (v.problems.length) throw new Error(v.problems.join(' '));
    const lv = LOCK.plain(input);
    lv.best = v.a.moves;
    if (!v.capped) delete lv.sol;
    store.write(parts[1], lv);
    return send(res, 200, { id: parts[1], level: lv });
  }
  if (parts[0] === 'levels' && parts[1] && req.method === 'DELETE') { if (!store.has(parts[1])) throw new Error('no such level'); store.remove(parts[1]); return send(res, 200, { index: store.index() }); }
  if (parts[0] === 'index' && req.method === 'PUT') { store.writeIndex(await body(req)); return send(res, 200, { index: store.index() }); }
  send(res, 404, { error: 'not found' });
}
http.createServer((req, res) => {
  let url = decodeURIComponent(req.url.split('?')[0]);
  if (admin && url.startsWith('/editor/api/')) return api(req, res, url.slice(12).split('/')).catch((e) => send(res, 400, { error: e.message }));
  if (admin && url === '/editor') { res.writeHead(302, { Location: '/editor/' }); return res.end(); }
  if (url.endsWith('/')) url += 'index.html';
  const file = path.join(root, url);
  if (req.method !== 'GET' || !open(url) || !fs.existsSync(file)) return send(res, 404, 'Not found', 'text/plain');
  send(res, 200, fs.readFileSync(file), TYPES[path.extname(file)] || 'application/octet-stream');
}).listen(port, admin ? '127.0.0.1' : process.env.HOST || '127.0.0.1', () => console.log(`La Cerradura: http://localhost:${port}/` + (admin ? `   editor: http://localhost:${port}/editor/` : '   (game only; add --admin for the editor)') + '   (Ctrl+C to stop)'));
