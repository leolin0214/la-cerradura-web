// The solver. LOCK.analyze returns null when the level is already solved or no win is found within the search cap.
//   moves  fewest moves      sol   one shortest solution [['flip', cell] | ['open', lock], ...]
//   total  positions reachable   alive  positions from which the level can still be solved
//   traps  moves that turn a solvable position into a lost one, out of `edges` moves from solvable positions
// Capped searches return the exact shortest solution without graph statistics.
// With { shortestOnly: true }, it returns after finding a shortest solution.
// With { optimalFirstMoves: true }, it stops at the shortest winning depth and counts optimal first actions.
// It applies the same rules as js/lock.js through the same block hooks, but keeps positions in flat arrays for speed.
// LOCK.replay plays a solution through js/lock.js itself, which cross-checks the two.
(function (g) {
  const LOCK = g.LOCK || require('./lock.js');
  LOCK.analyze = function (L, cap = 300000, { optimalFirstMoves = false, shortestOnly = false } = {}) {
    LOCK.parse(L);
    const n = L.n, nl = L.lockAt.length, nb = L.nb, pass = L.pass, q = new Int32Array(n);
    const hand = L.cell & ~L.fixed, veto = L.veto, blockers = L.blockers, spread = L.spread, after = L.after;
    const s0 = LOCK.start(L);
    if (LOCK.won(L, s0)) return null;
    let size = 1024, cols = new Int32Array(size), metas = new Int32Array(size), from = new Int32Array(size), how = new Int32Array(size), count = 1;
    let depths = optimalFirstMoves ? new Uint32Array(size) : null;
    let first = optimalFirstMoves ? new BigUint64Array(size) : null;
    let firstLegal = 0, winningDepth = Infinity, capped = false;
    const id = new Map(), start = [], edges = [], wins = [];
    cols[0] = s0.col; metas[0] = s0.meta; from[0] = -1;
    id.set((cols[0] >>> 0) + metas[0] * 4294967296, 0);
    let gmask = 0, gsize = 0;
    const group = (col, s) => {
      const c = (col >> s) & 1; let seen = 1 << s, mask = 1 << s, sz = 1, t = 0; q[t++] = s;
      for (let h = 0; h < t; h++) { const a = nb[q[h]]; for (let x = 0; x < a.length; x++) { const j = a[x];
        if ((seen >> j) & 1) continue;
        if ((pass >> j) & 1) { seen |= 1 << j; q[t++] = j; } else if (((col >> j) & 1) === c) { seen |= 1 << j; mask |= 1 << j; sz++; q[t++] = j; }
      } }
      gmask = mask; gsize = sz;
    };
    for (let h = 0; h < count; h++) {
      const col = cols[h], meta = metas[h];
      if (depths && depths[h] >= winningDepth) break;
      if (shortestOnly && !first && wins.length) break;
      if (!shortestOnly && !first) start.push(edges.length);
      if (col === 0) continue;
      const add = (c2, m2, move) => {
        const bit = first && (h === 0 ? 1n << BigInt(move >= 0 ? move : n - 1 - move) : first[h]);
        if (first && h === 0) firstLegal++;
        const key = (c2 >>> 0) + m2 * 4294967296; let j = id.get(key);
        if (j === undefined) {
          j = count++;
          if (j >= size) {
            size *= 2;
            const grow = (a) => { const b = new a.constructor(size); b.set(a); return b; };
            cols = grow(cols); metas = grow(metas); from = grow(from); how = grow(how);
            if (first) { first = grow(first); depths = grow(depths); }
          }
          id.set(key, j); cols[j] = c2; metas[j] = m2; from[j] = h; how[j] = move;
          if (first) depths[j] = depths[h] + 1;
          if (c2 === 0) {
            wins.push(j);
            if (first) winningDepth = depths[j];
          }
        }
        if (first) {
          if (depths[j] === depths[h] + 1) first[j] |= bit;
        } else if (!shortestOnly) edges.push(j);
      };
      flips: for (let i = 0; i < n; i++) {
        if (!((hand >> i) & 1)) continue;
        for (let v = 0; v < veto.length; v++) if (veto[v](L, col, meta, i, 0)) continue flips;
        add(col ^ L.flipCol[i], meta | L.flipMeta[i], i);
      }
      opens: for (let k = 0; k < nl; k++) {
        if (!((meta >> k) & 1)) continue;
        group(col, L.lockAt[k]);
        for (let b = 0; b < blockers.length; b++) if (blockers[b](L, col, meta, k, gsize)) continue opens;
        let mask = gmask, next = meta & ~(1 << k);
        for (let s = 0; s < spread.length; s++) mask = spread[s](L, col, k, mask);
        for (let s = 0; s < after.length; s++) next = after[s](L, meta, k, next);
        add(col ^ mask, next, -1 - k);
      }
      if (count > cap) { capped = true; break; }
    }
    if (!wins.length) return null;
    const sol = [];
    for (let h = wins[0]; h > 0; h = from[h]) sol.unshift(how[h] >= 0 ? ['flip', how[h]] : ['open', -1 - how[h]]);
    if (shortestOnly && !first) return { moves: sol.length, sol };
    if (capped) return { moves: sol.length, sol, capped, total: count };
    if (first) {
      let mask = wins.reduce((m, h) => m | first[h], 0n), optimal = 0;
      for (; mask; mask &= mask - 1n) optimal++;
      return { moves: sol.length, sol, firstMovePrecision: optimal / firstLegal };
    }
    start.push(edges.length);
    // walk backwards from the solved positions
    const deg = new Int32Array(count + 1);
    for (const j of edges) deg[j + 1]++;
    for (let i = 0; i < count; i++) deg[i + 1] += deg[i];
    const pred = new Int32Array(edges.length), fill = deg.slice(0, count);
    for (let h = 0; h < count; h++) for (let e = start[h]; e < start[h + 1]; e++) pred[fill[edges[e]]++] = h;
    const alive = new Uint8Array(count), stack = wins.slice(); let na = 0;
    for (const w of stack) alive[w] = 1;
    while (stack.length) { const x = stack.pop(); na++; for (let e = deg[x]; e < deg[x + 1]; e++) { const p = pred[e]; if (!alive[p]) { alive[p] = 1; stack.push(p); } } }
    let traps = 0, ne = 0;
    for (let h = 0; h < count; h++) if (alive[h]) for (let e = start[h]; e < start[h + 1]; e++) { ne++; if (!alive[edges[e]]) traps++; }
    return { moves: sol.length, sol, total: count, alive: na, traps, edges: ne };
  };
  // plays a solution with the game's own rules; true when it ends solved
  LOCK.replay = function (L, sol) {
    LOCK.parse(L); let st = LOCK.start(L);
    for (const [what, x] of sol) {
      if (LOCK.won(L, st)) return false;
      if (what === 'flip') { if (!LOCK.canFlip(L, st, x, LOCK.held(L, st))) return false; st = LOCK.flip(L, st, x); }
      else { st = LOCK.open(L, st, x); if (!st) return false; }
    }
    return LOCK.won(L, st);
  };
  // the plain level (no parsed data), ready to save or to parse again
  LOCK.plain = (lv) => { const o = { grid: lv.grid.slice(), mark: lv.mark.slice() }; if (lv.extra && lv.extra.some((r) => /[^.]/.test(r))) o.extra = lv.extra.slice(); if (lv.best) o.best = lv.best; return o; };
  // everything the editor and tools/verify.js report about one level: { problems } or { stats, score, notes }
  LOCK.verify = function (lv, cap = 2000000, { shortestOnly = false } = {}) {
    const problems = LOCK.check(lv);
    if (problems.length) return { problems };
    const L = LOCK.parse(LOCK.plain(lv));
    if (LOCK.won(L, LOCK.start(L))) return { problems: ['The level starts solved.'] };
    const a = LOCK.analyze(L, cap, { shortestOnly });
    if (!a) return { problems: ['No solution found (unsolvable, or more than ' + cap + ' positions).'] };
    if (!LOCK.replay(LOCK.plain(lv), a.sol)) return { problems: ['The solver and the rules disagree on this level.'] };
    return { problems: [], a, score: shortestOnly || a.capped ? null : LOCK.score(a), cells: a.sol.map(([what, x]) => [what, what === 'open' ? L.lockAt[x] : x]) };
  };
  // the generator's stand-in for difficulty
  LOCK.score = (a) => a.moves + 3 * Math.log2(a.total / a.alive) + 10 * a.traps / a.edges;
})(typeof globalThis !== 'undefined' ? globalThis : this);
