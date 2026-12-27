// The solver. LOCK.analyze explores every position that can be reached. It returns null when the level is unsolvable
// (or already solved) or has more than `cap` positions, else
//   moves  fewest moves      sol   one shortest solution [['flip', cell] | ['open', lock], ...]
//   total  positions reachable   alive  positions from which the level can still be solved
//   traps  moves that turn a solvable position into a lost one, out of `edges` moves from solvable positions
// It applies the same rules as js/lock.js through the same block hooks, but keeps positions in flat arrays for speed.
// LOCK.replay plays a solution through js/lock.js itself, which cross-checks the two.
(function (g) {
  const LOCK = g.LOCK || require('./lock.js');
  LOCK.analyze = function (L, cap = 300000, onLimit) {
    LOCK.parse(L);
    const n = L.n, nl = L.lockAt.length, nb = L.nb, pass = L.pass, q = new Int32Array(n);
    const hand = L.cell & ~L.fixed, veto = L.veto, blockers = L.blockers, spread = L.spread, after = L.after;
    const s0 = LOCK.start(L);
    if (LOCK.won(L, s0)) return null;
    let size = 1024, cols = new Int32Array(size), metas = new Int32Array(size), from = new Int32Array(size), how = new Int32Array(size), count = 1;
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
    const gm = new Int32Array(nl), gs = new Int32Array(nl);
    for (let h = 0; h < count; h++) {
      const col = cols[h], meta = metas[h];
      start.push(edges.length);
      if (col === 0) wins.push(h);
      const add = (c2, m2, move) => {
        const key = (c2 >>> 0) + m2 * 4294967296; let j = id.get(key);
        if (j === undefined) {
          j = count++;
          if (j >= size) { size *= 2; const grow = (a) => { const b = new Int32Array(size); b.set(a); return b; }; cols = grow(cols); metas = grow(metas); from = grow(from); how = grow(how); }
          id.set(key, j); cols[j] = c2; metas[j] = m2; from[j] = h; how[j] = move;
        }
        edges.push(j);
      };
      let held = 0;
      for (let k = 0; k < nl; k++) if ((meta >> k) & 1) { group(col, L.lockAt[k]); gm[k] = gmask; gs[k] = gsize; held |= gmask; }
      const can = hand & ~held;
      flips: for (let i = 0; i < n; i++) {
        if (!((can >> i) & 1)) continue;
        for (let v = 0; v < veto.length; v++) if (veto[v](L, col, meta, i, held)) continue flips;
        add(col ^ L.flipCol[i], meta, i);
      }
      opens: for (let k = 0; k < nl; k++) {
        if (!((meta >> k) & 1)) continue;
        for (let b = 0; b < blockers.length; b++) if (blockers[b](L, col, meta, k, gs[k])) continue opens;
        let mask = gm[k], next = meta & ~(1 << k);
        for (let s = 0; s < spread.length; s++) mask = spread[s](L, col, k, mask);
        for (let s = 0; s < after.length; s++) next = after[s](L, meta, k, next);
        add(col ^ mask, next, -1 - k);
      }
      if (count > cap) { if (onLimit) onLimit(); return null; }
    }
    if (!wins.length) return null;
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
    const sol = [];
    for (let h = wins[0]; h > 0; h = from[h]) sol.unshift(how[h] >= 0 ? ['flip', how[h]] : ['open', -1 - how[h]]);   // breadth-first order, so wins[0] is nearest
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
  function recorded(L, cells) {
    if (!Array.isArray(cells) || !cells.length) return null;
    const sol = [];
    for (const move of cells) {
      if (!Array.isArray(move) || move.length !== 2) return null;
      const [what, i] = move;
      if (!Number.isInteger(i) || i < 0 || i >= L.n) return null;
      if (what === 'flip') sol.push([what, i]);
      else if (what === 'open' && L.lockOf[i] >= 0) sol.push([what, L.lockOf[i]]);
      else return null;
    }
    return LOCK.replay(L, sol) ? sol : null;
  }
  // the plain level (no parsed data), ready to save or to parse again
  LOCK.plain = (lv) => { const o = { grid: lv.grid.slice(), mark: lv.mark.slice() }; if (lv.extra && lv.extra.some((r) => /[^.]/.test(r))) o.extra = lv.extra.slice(); if (lv.best) o.best = lv.best; if (lv.sol !== undefined) o.sol = lv.sol; return o; };
  // A capped search can verify a recorded solution, but cannot report statistics or prove optimality.
  LOCK.verify = function (lv, cap = 2000000) {
    const problems = LOCK.check(lv);
    if (problems.length) return { problems };
    const L = LOCK.parse(LOCK.plain(lv));
    if (LOCK.won(L, LOCK.start(L))) return { problems: ['The level starts solved.'] };
    const sol = lv.sol === undefined ? null : recorded(L, lv.sol);
    if (lv.sol !== undefined && !sol) return { problems: ['The recorded solution is invalid or does not solve the level.'] };
    let capped = false;
    const a = LOCK.analyze(L, cap, () => { capped = true; });
    if (!a) {
      if (capped && sol) return { problems: [], capped, a: { moves: sol.length, sol }, cells: lv.sol };
      return { capped, problems: [capped ? 'The solver reached its limit of ' + cap.toLocaleString('en-US') + ' positions.' : 'No solution found.'] };
    }
    if (!LOCK.replay(LOCK.plain(lv), a.sol)) return { problems: ['The solver and the rules disagree on this level.'] };
    return { problems: [], a, score: LOCK.score(a), cells: a.sol.map(([what, x]) => [what, what === 'open' ? L.lockAt[x] : x]) };
  };
  // the generator's stand-in for difficulty
  LOCK.score = (a) => a.moves + 3 * Math.log2(a.total / a.alive) + 10 * a.traps / a.edges;
})(typeof globalThis !== 'undefined' ? globalThis : this);
