const LOCK = require('../js/load.js'), store = require('./store.js');

const TRIALS = 200, CAP = 1_000_000;
const key = (s) => (s.col >>> 0) + s.meta * 2 ** 32;
function pop(bits) {
  let count = 0;
  for (; bits; bits &= bits - 1) count++;
  return count;
}

function choices(L, st) {
  const next = [];
  for (let i = 0; i < L.n; i++) if (LOCK.canFlip(L, st, i, 0)) next.push(LOCK.flip(L, st, i));
  for (let k = 0; k < L.lockAt.length; k++) {
    const opened = LOCK.open(L, st, k);
    if (opened) next.push(opened);
  }
  return next;
}

function rollout(L, budget, pick) {
  let st = LOCK.start(L);
  const seen = new Set([key(st)]);
  for (let i = 0; i < budget && !LOCK.won(L, st); i++) {
    const next = pick(choices(L, st), seen);
    if (!next) return false;
    st = next;
    seen.add(key(st));
  }
  return LOCK.won(L, st);
}

function evaluate(slot, id, lv) {
  const L = LOCK.parse(lv);
  const a = LOCK.analyze(L, CAP, { optimalFirstMoves: true });
  if (!a || a.capped || !LOCK.replay(L, a.sol)) throw new Error(slot + ': could not verify its best and optimal first moves');
  const best = a.moves, firstMovePrecision = a.firstMovePrecision, budget = Math.max(best * 2, best + 6);
  const rng = LOCK.rng(parseInt(slot, 36));
  let wins = 0;
  for (let i = 0; i < TRIALS; i++) if (rollout(L, budget, (next) => next[rng.ri(next.length)])) wins++;
  const randomWinRate = wins / TRIALS;
  const greedySolved = rollout(L, budget, (next, seen) => {
    let best = null, lowest = Infinity;
    for (const s of next) {
      if (seen.has(key(s))) continue;
      const score = (L.n + 1) * pop(s.col & L.fixed) + pop(s.col);
      if (score < lowest) { best = s; lowest = score; }
    }
    return best;
  });
  const difficulty = 1 + Math.round(9 * (0.5 * (1 - firstMovePrecision) + 0.3 * (1 - randomWinRate) + 0.2 * Number(!greedySolved)));
  return { slot, id, best, randomWinRate, greedySolved, firstMovePrecision, difficulty };
}

const rows = Object.entries(store.index().levels).sort().map(([slot, id]) => evaluate(slot, id, store.read(id)));
if (process.argv.includes('--json')) console.log(JSON.stringify(rows));
else {
  const pct = (n) => (100 * n).toFixed(1) + '%';
  const avg = (levels, key) => levels.reduce((total, x) => total + x[key], 0) / levels.length;
  const range = (levels, key) => {
    const values = levels.map((x) => x[key]);
    return Math.min(...values) + '–' + Math.max(...values);
  };
  for (const chapter of new Set(rows.map((x) => x.slot[0]))) {
    const levels = rows.filter((x) => x.slot[0] === chapter);
    console.log(`${chapter}: best ${range(levels, 'best')}; difficulty ${range(levels, 'difficulty')} (mean ${avg(levels, 'difficulty').toFixed(1)}); random ${pct(avg(levels, 'randomWinRate'))}; greedy ${levels.filter((x) => x.greedySolved).length}/${levels.length}; optimal first moves ${pct(avg(levels, 'firstMovePrecision'))}`);
  }
  const flags = (test, value) => rows.filter(test).map((x) => `${x.slot} (${value(x)})`).join(', ') || 'none';
  console.log('Best ≤ 2: ' + flags((x) => x.best <= 2, (x) => x.best));
  console.log('Random wins ≥ 50%: ' + flags((x) => x.randomWinRate >= 0.5, (x) => pct(x.randomWinRate)));
}
