// node tools/verify.js [--json]  — checks every level file, solves it, replays the answer with the game's own rules
// and prints how hard each level is. Also checks levels/index.json. Exits with 1 if anything is wrong.
const LOCK = require('../js/load.js'), store = require('./store.js');
const json = process.argv.includes('--json'), ix = store.index(), slotOf = {}, sols = [];
let bad = 0;
for (const s of Object.keys(ix.levels).sort()) {
  if (!store.SLOT.test(s)) { bad++; console.log('index: bad place', s); }
  if (!store.has(ix.levels[s])) { bad++; console.log('index:', s, 'points to a missing level', ix.levels[s]); continue; }
  if (slotOf[ix.levels[s]]) { bad++; console.log('index:', s, 'and', slotOf[ix.levels[s]], 'are the same level'); }
  slotOf[ix.levels[s]] = s;
}
const order = [...Object.keys(ix.levels).sort().map((s) => ix.levels[s]).filter((id) => store.has(id)), ...store.ids().filter((id) => !slotOf[id])];
for (const id of order) {
  const lv = store.read(id), v = LOCK.verify(lv), name = (slotOf[id] || 'spare').padEnd(5) + ' ' + id;
  if (v.problems.length) { bad++; console.log(name, ' FAILED:', v.problems.join(' ')); continue; }
  if (v.a.moves !== lv.best) { bad++; console.log(name, ' "best" says', lv.best, 'but the ' + (v.capped ? 'recorded solution takes' : 'fewest moves are'), v.a.moves); continue; }
  if (slotOf[id]) sols.push({ slot: slotOf[id], id, moves: v.cells, ...(lv.sol ? { recorded: true } : {}) });
  if (!json) console.log(v.capped ? `${name}  recorded solution: ${v.a.moves} moves (search limit reached; fewest unknown)` : `${name}  fewest moves ${String(v.a.moves).padStart(2)}  positions ${String(v.a.total).padStart(6)}  still solvable ${(100 * v.a.alive / v.a.total).toFixed(0).padStart(3)}%  losing moves ${(100 * v.a.traps / v.a.edges).toFixed(0).padStart(2)}%`);
}
if (json) console.log(JSON.stringify(sols));
else console.log(bad ? bad + ' problems' : `all ${order.length} levels solvable (${sols.length} in the game, ${order.length - sols.length} spare)`);
process.exitCode = bad ? 1 : 0;
