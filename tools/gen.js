// node tools/gen.js <place> [seconds] [seed] [--assign]
// Searches for a level with the built-in recipe of a place and saves it as a new level file.
// With --assign the place in levels/index.json is pointed at the new level. The editor does the same with more control.
const LOCK = require('../js/load.js'), store = require('./store.js');
const args = process.argv.slice(2).filter((a) => !a.startsWith('--')), place = args[0] || '';
if (!/^[A-Z](0[1-9]|10)$/.test(place) || !LOCK.RECIPE_CHAPTERS.includes(place[0])) { console.error('usage: node tools/gen.js <place> [seconds] [seed] [--assign] (chapters: ' + LOCK.RECIPE_CHAPTERS + ', levels 01–10)'); process.exit(1); }
const ch = place.charCodeAt(0) - 65, j = +place.slice(1) - 1;
const best = LOCK.search(LOCK.recipe(ch, j), { seconds: +args[1] || 20, seed: 77 + ch * 10 + j + 1 + 1000 * (+args[2] || 0), cap: +process.env.CAP || 80000 });
if (!best) { console.error('no level found for ' + place); process.exit(1); }
const id = store.newId();
store.write(id, best.lv);
console.log(`tried ${best.tried}, kept ${best.valid}; saved levels/${id}.json  score ${best.score.toFixed(1)}  ${JSON.stringify(best.stats)}`);
if (process.argv.includes('--assign')) { const ix = store.index(); ix.levels[place] = id; store.writeIndex(ix); console.log(place, 'now points to', id); }
