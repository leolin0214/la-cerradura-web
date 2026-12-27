// Reads and writes the level files: levels/<id>.json for each level and levels/index.json, which gives every
// level its place in the game ("A01": "<id>") and every chapter its name.
const fs = require('fs'), path = require('path'), crypto = require('crypto');
const dir = path.join(__dirname, '..', 'levels'), indexFile = path.join(dir, 'index.json');
const ID = /^[a-z0-9]{4,16}$/, SLOT = /^[A-Z][0-9]{2}$/;
const file = (id) => { if (!ID.test(id)) throw new Error('bad level id: ' + id); return path.join(dir, id + '.json'); };
// rows stay on their own lines so a level can be read as a picture
const text = (lv) => { const o = { grid: lv.grid, mark: lv.mark }; if (lv.extra) o.extra = lv.extra; o.best = lv.best; if (lv.sol !== undefined) o.sol = lv.sol; return JSON.stringify(o, null, 2) + '\n'; };
const store = {
  ID, SLOT, dir,
  ids: () => fs.readdirSync(dir).filter((f) => f.endsWith('.json') && f !== 'index.json').map((f) => f.slice(0, -5)).sort(),
  has: (id) => ID.test(id) && fs.existsSync(file(id)),
  read: (id) => JSON.parse(fs.readFileSync(file(id), 'utf8')),
  write(id, lv) { fs.mkdirSync(dir, { recursive: true }); fs.writeFileSync(file(id), text(lv)); },
  remove(id) { fs.unlinkSync(file(id)); const ix = store.index(); for (const s in ix.levels) if (ix.levels[s] === id) delete ix.levels[s]; store.writeIndex(ix); },
  newId() { for (;;) { const id = crypto.randomInt(36 ** 6).toString(36).padStart(6, '0'); if (!store.has(id)) return id; } },
  index: () => (fs.existsSync(indexFile) ? JSON.parse(fs.readFileSync(indexFile, 'utf8')) : { chapters: {}, levels: {} }),
  // slots in order, each with a level that exists
  writeIndex(ix) {
    const levels = {};
    for (const s of Object.keys(ix.levels).sort()) {
      if (!SLOT.test(s)) throw new Error('bad place: ' + s + ' (a letter and two digits, like A01)');
      if (!store.has(ix.levels[s])) throw new Error('place ' + s + ' points to a level that does not exist: ' + ix.levels[s]);
      levels[s] = ix.levels[s];
    }
    const chapters = {};
    for (const c of Object.keys(ix.chapters || {}).sort()) if (/^[A-Z]$/.test(c)) chapters[c] = String(ix.chapters[c]);
    fs.mkdirSync(dir, { recursive: true });
    fs.writeFileSync(indexFile, JSON.stringify({ chapters, levels }, null, 2) + '\n');
  },
  // the levels of the game in play order: [{ slot, id, lv }]
  ordered() { const ix = store.index(); return Object.keys(ix.levels).sort().map((slot) => ({ slot, id: ix.levels[slot], lv: store.read(ix.levels[slot]) })); },
};
module.exports = store;
