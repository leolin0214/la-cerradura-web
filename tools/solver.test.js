const assert = require('node:assert/strict');
const { test } = require('node:test');
const LOCK = require('../js/load.js');

test('only a lock changes a permanent pin, and the anchor can be flipped by hand', () => {
  const L = LOCK.parse({ grid: ['wW'], mark: ['L.'] });
  const st = LOCK.start(L);
  assert.equal(LOCK.held(L, st), 0);
  assert.equal(LOCK.canFlip(L, st, 0, 0), true);
  assert.equal(LOCK.canFlip(L, st, 1, 0), false);
  assert.equal(LOCK.won(L, LOCK.open(L, st, 0)), true);
});

test('winning states are terminal; a cap preserves a discovered shortest win', () => {
  const L = { grid: ['w'], mark: ['L'] };
  const sol = [['flip', 0]];
  assert.deepEqual(LOCK.analyze(L, 3), { moves: 1, sol, total: 3, alive: 3, traps: 0, edges: 2 });
  assert.deepEqual(LOCK.analyze(L, 2), { moves: 1, sol, total: 3, capped: true });
  assert.deepEqual(LOCK.analyze(L, 2, { shortestOnly: true }), { moves: 1, sol });
  assert.equal(LOCK.replay(L, [...sol, ['open', 0], ['flip', 0]]), false);
  assert.equal(LOCK.analyze({ grid: ['ww'], mark: ['..'] }, 1), null);
});

test('optimal first actions merge across shortest paths, including equivalent twin actions', () => {
  const shortest = (grid, extra) => LOCK.analyze({ grid: [grid], mark: ['..'], extra: extra && [extra] }, 10,
    { optimalFirstMoves: true });
  assert.equal(shortest('wb').firstMovePrecision, 0.5);
  assert.equal(shortest('ww').firstMovePrecision, 1);
  assert.equal(shortest('ww', 'aa').firstMovePrecision, 1);
  assert.equal(shortest('bb'), null);
  assert.equal(shortest('wW'), null);
});
