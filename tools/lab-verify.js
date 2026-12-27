const assert = require('node:assert/strict');
const lab = require('../js/lab-engine');

function greedy(G) {
  const q = [[0, 0]], visited = new Set([0]);
  for (const [h, steps] of q) {
    if (!G.states[h].dark && G.winners.includes(h)) return steps;
    const min = Math.min(...G.edges[h].map(e => lab.pop(G.states[e.to].dark)));
    for (const e of G.edges[h]) {
      if (lab.pop(G.states[e.to].dark) !== min || visited.has(e.to)) continue;
      visited.add(e.to); q.push([e.to, steps + 1]);
    }
  }
  return null;
}

function backward(b, G, budget) {
  const goal = new Set(G.winners), seen = new Set([0]);
  let h = 0;
  for (let step = 0; step < budget; step++) {
    const s = G.states[h];
    const reservation = b.locks.map((_, k) => {
      const cover = lab.group(b, s, k) & s.dark;
      return { k, merit: lab.pop(cover) + lab.pop(cover & b.pins) };
    }).filter(({ k }) => s.closed & lab.bit(k)).sort((a, z) => z.merit - a.merit)[0];
    const final = reservation?.k;
    const direct = G.edges[h].find(e => goal.has(e.to));
    if (direct) return step + 1;
    let best = null, score = Infinity;
    for (const e of G.edges[h]) {
      if (seen.has(e.to) || (e.type === 'lock' && e.i === final)) continue;
      const next = G.states[e.to], reserve = final === undefined ? 0 : lab.group(b, next, final);
      const outside = next.dark & ~reserve;
      const cost = 2 * lab.pop(outside & b.pins) + lab.pop(outside) + lab.pop(next.closed);
      if (cost < score) { best = e; score = cost; }
    }
    if (!best) return null;
    h = best.to;
    seen.add(h);
  }
  return null;
}

function odds(G, budget) {
  let prev = new Float64Array(G.states.length), next = new Float64Array(G.states.length);
  for (const h of G.winners) prev[h] = next[h] = 1;
  for (let i = 0; i < budget; i++) {
    for (let h = 0; h < G.states.length; h++) {
      const e = G.edges[h];
      if (e.length) next[h] = e.reduce((sum, t) => sum + prev[t.to], 0) / e.length;
    }
    [prev, next] = [next, prev];
  }
  return prev[0];
}

function viableOpenings(G) {
  const predecessors = G.states.map(() => []);
  for (const [from, edges] of G.edges.entries()) {
    for (const e of edges) predecessors[e.to].push(from);
  }
  const queue = [...G.winners], canWin = new Set(queue);
  for (const h of queue) {
    for (const from of predecessors[h]) {
      if (!canWin.has(from)) { canWin.add(from); queue.push(from); }
    }
  }
  const setup = new Set([0]), first = new Set();
  for (const h of setup) {
    for (const e of G.edges[h]) {
      if (e.type === 'flip') setup.add(e.to);
      else if (canWin.has(e.to)) first.add(String.fromCharCode(65 + e.i));
    }
  }
  const minOpenings = lab.pop(G.states[0].closed) - Math.max(...G.winners.map(h => lab.pop(G.states[h].closed)));
  return { first: [...first].sort(), minOpenings };
}

function verify(level) {
  assert(lab.names[level.rule], level.id);
  assert(level.grid.every(r => r.length === level.grid[0].length && /^[bwBWSs#]+$/.test(r)), level.id);
  assert(level.locks.length && level.locks.length <= 5, level.id);
  const b = lab.board(level), ids = new Set();
  if (level.rule === 'free') {
    assert(b.h <= 5 && b.w <= 5 && (b.start.dark & b.pins), level.id);
    assert.equal(lab.held(b, b.start), 0, level.id);
    for (const [i, c] of [...b.cells].entries()) {
      assert.equal(Boolean(lab.move(b, b.start, 'flip', i)), /[bw]/.test(c), level.id);
    }
  }
  for (const [k, l] of b.locks.entries()) {
    assert(Number.isInteger(l.at) && (b.active & lab.bit(l.at)) && !ids.has(l.at), level.id);
    ids.add(l.at);
    if (l.shift) {
      assert(level.rule === 'shift' && l.shift.by !== k && b.locks[l.shift.by], level.id);
      assert(Number.isInteger(l.shift.to) && l.shift.to !== l.at && (b.active & lab.bit(l.shift.to)), level.id);
    }
    for (const [i, want] of l.claims || []) assert(level.rule === 'share' && /[Ss]/.test(b.cells[i]) && typeof want === 'boolean', level.id);
  }
  if (level.rule === 'share') {
    for (const [i, c] of [...b.cells].entries()) if (/[Ss]/.test(c)) {
      const claims = b.locks.flatMap(l => (l.claims || []).filter(([j]) => j === i).map(([, want]) => want));
      assert.equal(claims.length, 2, level.id);
      assert.notEqual(claims[0], claims[1], level.id);
    }
  }
  const G = lab.graph(b);
  assert(G.path?.length > 0, level.id);
  assert.equal(G.path.length, level.best, level.id);
  let s = b.start;
  for (const { type, i } of G.path) {
    s = lab.move(b, s, type, i);
    assert(s, level.id);
  }
  assert(lab.won(b, s), level.id);
  const route = level.rule === 'free' ? viableOpenings(G) : {};
  if (level.rule === 'free') {
    assert(route.minOpenings >= 2 && route.first.length < b.locks.length, level.id);
    assert.equal(route.minOpenings, b.locks.length, level.id);
  }
  return { id: level.id, rule: level.rule, size: b.h + '×' + b.w, best: G.path.length, path: G.path, states: G.states.length,
    greedy: greedy(G), backward: backward(b, G, 4 * G.path.length), randomBest: odds(G, G.path.length), random: odds(G, 4 * G.path.length), ...route };
}

if (require.main === module) {
  const levels = require('../lab-levels.json'), ids = new Set();
  for (const l of levels) { assert(!ids.has(l.id)); ids.add(l.id); }
  for (const rule of Object.keys(lab.names)) {
    const family = levels.filter(l => l.rule === rule);
    if (rule === 'free') assert.equal(family.length, 12, rule);
    else assert(family.length >= 3 && family.length <= 4, rule);
    const rounds = rule === 'free' ? [family.slice(0, 5), family.slice(5)] : [family];
    for (const round of rounds) assert(round.every((l, i) => !i || l.best >= round[i - 1].best), rule);
  }
  const results = levels.map(verify);
  if (process.argv.includes('--json')) console.log(JSON.stringify(results));
  else {
    for (const x of results) console.log(x.id, x.size, 'best', x.best, 'greedy', x.greedy ?? 'fail', 'backward', x.backward ?? 'fail', 'random', x.random.toPrecision(3));
    console.log(`all ${results.length} lab levels solved at their declared best and replayed`);
  }
}
module.exports = { verify, greedy, backward, odds };
