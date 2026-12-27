// The generator. Random boards are explored completely by the solver; LOCK.search keeps the board that needs the
// most moves and has the largest share of positions from which it can no longer be solved.
//
// A recipe says what a level should contain:
//   r c      board size          len    fewest moves wanted        easy   an opening level, which may be forgiving
//   locks free   [min, max] number of locks and of free cells (cells that are nothing else are pinned)
//   blocks   { blockId: amount }  amount is [min, max], or a plain number for blocks counted in locks
// How each block is placed, and how to test that it matters, is in the block's own file (its `gen` part).
(function (g) {
  const LOCK = g.LOCK || require('./lock.js');
  const copy = (x) => JSON.parse(JSON.stringify(x));
  const rows = (a, C) => { const o = []; for (let i = 0; i < a.length; i += C) o.push(a.slice(i, i + C).join('')); return o; };
  const flat = (lv) => ({ g: lv.grid.join('').split(''), m: lv.mark.join('').split(''), e: (lv.extra ? lv.extra.join('') : '.'.repeat(lv.grid.join('').length)).split('') });
  const level = (g, m, e, C) => { const lv = { grid: rows(g, C), mark: rows(m, C) }; if (e.some((ch) => ch !== '.')) lv.extra = rows(e, C); return lv; };

  LOCK.rng = function (seed) {
    const rnd = () => { seed |= 0; seed = (seed + 0x6d2b79f5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
    const ri = (n) => Math.floor(rnd() * n);
    return { rnd, ri, between: ([a, b]) => a + ri(b - a + 1), shuffle: (a) => { for (let i = a.length - 1; i > 0; i--) { const j = ri(i + 1); [a[i], a[j]] = [a[j], a[i]]; } return a; } };
  };

  // the recipe used for level j (0-9) of chapter ch (0-9) of the 100 built-in levels
  LOCK.recipe = function (ch, j) {
    const sizes = ch === 0 ? [[3, 3], [3, 4], [4, 4], [4, 4], [4, 5], [4, 5], [5, 5], [5, 5], [5, 6], [5, 6]]
      : ch === 9 ? [[5, 5], [5, 5], [5, 6], [5, 6], [5, 6], [5, 6], [5, 6], [5, 6], [5, 6], [5, 6]]
      : [[3, 4], [4, 4], [4, 5], [4, 5], [5, 5], [5, 5], [5, 6], [5, 6], [5, 6], [5, 6]];
    const [r, c] = sizes[j], n = r * c;
    const S = { r, c, len: Math.min(9, 2 + Math.floor(j * 0.7) + (ch ? 1 : 0)),
      locks: n <= 12 ? [1, 2] : n <= 16 ? [2, 2] : n <= 20 ? [2, 3] : n <= 25 ? [3, 3] : [3, 4],
      free: [Math.round(n * 0.18), Math.round(n * 0.3)] };
    const B = { wall: n < 20 ? 0 : n < 25 ? [0, 2] : n < 30 ? [1, 3] : [1, 4] };
    if (ch === 0 && j === 0) Object.assign(S, { locks: [1, 1], free: [8, 8], easy: 1 });
    Object.assign(B, [
      {},
      { count: 1 + (j > 2) + (j > 6) },
      { bridge: [1, 1 + (j / 3 | 0)], count: +(j > 4) },
      { crack: [2, 2 + (j / 2 | 0)], count: +(j > 3), bridge: j > 6 ? [1, 2] : 0 },
      { twin: [1, 1 + (j / 4 | 0)], count: +(j > 4), crack: j > 6 ? [1, 3] : 0 },
      { double: 1 + (j > 6), bridge: j > 3 ? [1, 2] : 0, count: +(j > 7) },
      { blast: 1 + (j > 6), twin: j > 3 ? [1, 2] : 0, count: +(j > 7) },
      { tunnel: [1, 1 + (j > 4)], crack: j > 3 ? [1, 3] : 0, double: +(j > 6) },
      { shade: 1 + (j > 5), blast: +(j > 3), bridge: j > 6 ? [1, 2] : 0 },
      [{ count: 1, bridge: [1, 2] }, { crack: [2, 3], twin: [1, 1] }, { double: 1, tunnel: [1, 1] }, { blast: 1, shade: 1 },
        { count: 2, crack: [2, 4], tunnel: [1, 1] }, { twin: [1, 2], double: 1, bridge: [1, 2] }, { blast: 1, crack: [2, 4], count: 1 },
        { shade: 1, tunnel: [1, 2], twin: [1, 2] }, { double: 1, blast: 1, bridge: [1, 2], crack: [2, 3] },
        { shade: 1, double: 1, tunnel: [1, 1], twin: [1, 1], count: 1, crack: [1, 2] }][j],
    ][ch]);
    S.blocks = {}; for (const k in B) if (B[k]) S.blocks[k] = B[k];
    if (j === 0 && ch) S.easy = 1;
    if (S.blocks.crack) S.free = [S.free[0] - 1, S.free[1] - 2];
    if (ch === 8 && j < 2) Object.assign(S, { r: 4, c: 4 + j, locks: [2, 2] });   // a shade lock needs a second lock to recolor it
    // boards with many kinds of block have far more positions, so they get fewer free cells
    const kinds = ['crack', 'twin', 'tunnel', 'double'].filter((k) => S.blocks[k]).length;
    if (kinds >= 2 && n >= 25) S.free = [Math.max(2, S.free[0] - 2 * kinds + 1), Math.max(3, S.free[1] - 2 * kinds)];
    return LOCK.fitRecipe(S);
  };
  // the blocks a recipe uses, in the order they are placed, with their amounts
  const used = (S) => LOCK.blocks.filter((b) => b.gen && S.blocks && S.blocks[b.id]).map((b) => ({ b, amount: S.blocks[b.id] })).sort((x, y) => x.b.gen.stage - y.b.gen.stage);
  // makes sure there are enough locks for the blocks that are counted in locks
  LOCK.fitRecipe = function (S) {
    let typed = 0, most = 0;
    for (const { b, amount } of used(S)) if (b.gen.amount === 'count') { if (b.gen.stage < 30) typed += amount; else most = Math.max(most, amount); }
    const need = Math.max(typed, most);
    S.locks = [Math.min(LOCK.MAX_LOCKS, Math.max(S.locks[0], need)), Math.min(LOCK.MAX_LOCKS, Math.max(S.locks[1], need))];
    return S;
  };

  // one random board for a recipe. Stages: 10-19 special cells, 20 locks, 21-29 kinds of lock, 30-39 marks on cells,
  // 40 free cells, 50+ anything that needs the finished board.
  function candidate(S, R) {
    const n = S.r * S.c, cells = R.shuffle([...Array(n).keys()]), pw = 0.3 + R.rnd() * 0.3;
    const ctx = { S, R, n, take: (k) => cells.splice(0, k), locks: [], untyped: [],
      grid: Array.from({ length: n }, () => (R.rnd() < pw ? 'W' : 'B')), mark: new Array(n).fill('.'), extra: new Array(n).fill('.'),
      level: () => level(ctx.grid, ctx.mark, ctx.extra, S.c) };
    const free = (i) => { ctx.grid[i] = LOCK.recast(ctx.grid[i], ['b', 'w']); };
    const steps = used(S).map(({ b, amount }) => ({ at: b.gen.stage, run: () => b.gen.place(ctx, Array.isArray(amount) ? R.between(amount) : amount) }));
    steps.push({ at: 20, run() { ctx.locks = ctx.take(R.between(S.locks)); for (const i of ctx.locks) { ctx.mark[i] = 'L'; free(i); } ctx.untyped = R.shuffle(ctx.locks.slice()); } });
    steps.push({ at: 40, run() { for (const i of ctx.take(R.between(S.free))) if ('BW'.includes(ctx.grid[i])) free(i); } });
    steps.sort((x, y) => x.at - y.at).forEach((s) => s.run());
    return ctx.level();
  }
  // a small change to a level that is already close: recolor a cell, pin or free one, swap two cells, or a block's own change
  function mutate(lv, S, R) {
    const C = lv.grid[0].length, { g, m, e } = flat(lv), own = used(S).filter(({ b }) => b.gen.mutate);
    const pick = (ok) => { const a = g.map((_, i) => i).filter(ok); return a.length ? a[R.ri(a.length)] : -1; };
    for (let t = 1 + R.ri(2); t > 0; t--) {
      const op = R.rnd();
      if (op < 0.4) { const i = pick((i) => LOCK.swapColor(g[i]) !== g[i]); if (i >= 0) g[i] = LOCK.swapColor(g[i]); }
      else if (op < 0.7) { const i = pick((i) => 'bwBW'.includes(g[i])); if (i >= 0) g[i] = LOCK.recast(g[i], 'bw'.includes(g[i]) ? ['B', 'W'] : ['b', 'w']); }
      else if (op < 0.85 || !own.length) { const i = R.ri(g.length), j = R.ri(g.length); [g[i], g[j]] = [g[j], g[i]]; [m[i], m[j]] = [m[j], m[i]]; [e[i], e[j]] = [e[j], e[i]]; }
      else own[R.ri(own.length)].b.gen.mutate(m, R);
    }
    return level(g, m, e, C);
  }

  // Random boards first; once some can be solved, most new boards are small changes to the best ones so far.
  // opts: seconds, seed, cap (positions explored per board), progress(info) called about twice a second.
  // Returns null, or { lv (with best), score, soft, stats }.
  LOCK.search = function (S, opts = {}) {
    const R = LOCK.rng(opts.seed || 1), CAP = opts.cap || 80000, until = Date.now() + (opts.seconds || 20) * 1000;
    let best = null, tried = 0, valid = 0, told = Date.now(); const pool = [];
    const shortest = (lv) => LOCK.analyze(copy(lv), CAP, { shortestOnly: true });
    const h = { copy, analyze: shortest, dead: (lv) => !shortest(lv),
      without: (lv, chars) => ({ ...lv, extra: (lv.extra || lv.grid.map((r) => '.'.repeat(r.length))).map((r) => r.replace(/./g, (ch) => (chars.includes(ch) ? '.' : ch))) }) };
    const blocks = used(S).map((u) => u.b);
    const tests = blocks.filter((b) => b.gen.matters), musts = blocks.filter((b) => b.gen.required);
    const slack = Math.max(0, tests.length - 3);                                    // with four or more kinds of block that can be tested, three must matter
    while (Date.now() < until) {
      const lv = pool.length && R.rnd() < (pool[0].rank >= 10000 ? 0.5 : 0.2) ? mutate(pool[R.ri(pool.length)].lv, S, R) : candidate(S, R); tried++;
      if (opts.progress && Date.now() - told > 500) { told = Date.now(); opts.progress({ tried, valid, best }); }
      if (LOCK.check(lv).length) continue;
      const a = shortest(lv);
      if (!a) continue;
      const L = LOCK.parse(copy(lv)), opens = a.sol.filter((m) => m[0] === 'open').map((m) => m[1]);
      let met = 0, hard = true, fails = 0;
      if (new Set(opens).size === L.lockAt.length) met++; else hard = false;        // the shortest way uses every lock
      for (const b of musts) if (b.gen.required(L, a, opens)) met++; else hard = false;
      for (const b of tests) if (b.gen.matters(lv, a, h)) met++; else fails++;     // each special block must matter
      if (fails > slack) hard = false;
      const graph = hard ? LOCK.analyze(copy(lv), CAP) : null;
      const complete = graph && !graph.capped;
      const soft = complete && a.moves >= (S.len || 0) && (!!S.easy || graph.alive <= graph.total * 0.4);   // wanted, but not required
      const score = complete ? LOCK.score(graph) : a.moves;
      const rank = (complete ? 10000 : 0) + met * 1000 + (soft ? 100 : 0) + score;
      if (pool.length < 8 || rank > pool[pool.length - 1].rank) {
        const key = JSON.stringify(lv);
        if (pool.some((p) => p.key === key)) continue;
        pool.push({ lv, rank, key }); pool.sort((x, y) => y.rank - x.rank); if (pool.length > 8) pool.pop();
      }
      if (!complete) continue;
      valid++;
      if (!best || (soft && !best.soft) || (soft === best.soft && score > best.score)) best = { lv: { ...lv, best: a.moves }, score, soft, tried, valid, stats: { moves: a.moves, total: graph.total, alive: graph.alive, traps: graph.traps, edges: graph.edges } };
    }
    if (best) { best.tried = tried; best.valid = valid; }
    return best;
  };
  // for a finished level: does each of its blocks matter? [{ id, name, ok }] for the blocks that can be tested
  LOCK.matters = function (lv, a, cap = 300000) {
    const L = LOCK.parse(copy(LOCK.plain(lv)));
    const shortest = (v) => LOCK.analyze(copy(LOCK.plain(v)), cap, { shortestOnly: true });
    const h = { copy, analyze: shortest, dead: (v) => !shortest(v),
      without: (v, chars) => ({ ...v, extra: (v.extra || v.grid.map((r) => '.'.repeat(r.length))).map((r) => r.replace(/./g, (ch) => (chars.includes(ch) ? '.' : ch))) }) };
    const plain = { ...LOCK.plain(lv), extra: lv.extra || lv.grid.map((r) => '.'.repeat(r.length)) };
    return LOCK.blocks.filter((b) => b.gen && b.gen.matters && b.has && b.has(L)).map((b) => ({ id: b.id, name: b.name, ok: !!b.gen.matters(plain, a, h) }));
  };
})(typeof globalThis !== 'undefined' ? globalThis : this);
