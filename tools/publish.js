// node tools/publish.js [folder]  — copies what players need into dist/ (or the folder given): the page, the sounds, the
// rules and the levels that have a place in levels/index.json. The editor, the solver, the generator, the tools
// and spare levels are left out. Put the folder on any static web host.
const fs = require('fs'), path = require('path');
const LOCK = require('../js/load.js'), store = require('./store.js');
const root = path.join(__dirname, '..'), out = path.resolve(process.argv[2] || path.join(root, 'dist'));
const ix = store.index(), ids = Object.values(ix.levels);
let bad = 0;
for (const id of ids) { const v = LOCK.verify(store.read(id)); if (v.problems.length) { bad++; console.error(id, v.problems.join(' ')); } }
if (bad) { console.error('Not published: ' + bad + ' level(s) have problems.'); process.exit(1); }
const files = ['index.html', 'style.css', 'js/load.js', 'js/view.js', 'js/sound.js', 'js/app.js', 'sounds/toggle.wav', 'sounds/unlock.wav', 'sounds/complete.wav', ...LOCK.FILES.rules.map((f) => 'js/' + f), 'levels/index.json', ...ids.map((id) => 'levels/' + id + '.json')];
fs.rmSync(out, { recursive: true, force: true });
for (const f of files) { fs.mkdirSync(path.dirname(path.join(out, f)), { recursive: true }); fs.copyFileSync(path.join(root, f), path.join(out, f)); }
console.log(`${files.length} files (${ids.length} levels) copied to ${out}`);
