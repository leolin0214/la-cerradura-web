// Cracked cell: can be flipped by hand once, then it is pinned. Each cracked cell keeps one bit of the position:
// set once its flip has been used.
(function (g) {
  const LOCK = g.LOCK || require('../lock.js');
  const is = (k) => k === 'x' || k === 'y';
  LOCK.block({
    id: 'crack', name: 'Cracked cell',
    chars: { grid: 'xy' }, colors: ['x', 'y'],
    rule: 'A cell with a dashed square is cracked: you can flip it by hand once, then it is pinned.',
    has: (L) => L.kind.some(is),
    parse(L) {
      L.crack = new Array(L.n).fill(0);   // the cell's bit in meta, or 0
      L.kind.forEach((k, i) => { if (is(k)) { L.crack[i] = 1 << L.reserve(1); L.flipMeta[i] |= L.crack[i]; } });
      if (L.kind.some(is)) L.veto.push((L, col, meta, i) => (meta & L.crack[i] ? 'This cell is pinned.' : ''));
    },
    // once used it looks like a pinned cell
    cls: (L, st, i) => (!L.crack[i] ? '' : st.meta & L.crack[i] ? 'pin' : 'crack'),
    tile: '<rect class="dash" x="23" y="23" width="54" height="54" rx="3"/>',
    css: '.tile .dash { fill: none; stroke-linecap: round; opacity: 0; stroke: var(--bx); stroke-width: 3; stroke-dasharray: 5 7; }' +
      '.cell.white .dash { stroke: var(--wx); } .cell.crack .dash { opacity: 1; } .cell.lock .dash { opacity: 0; }',
    tools: [{ id: 'crack', label: 'Cracked', apply(c) { if (LOCK.pairs.some((p) => p.includes(c.g))) c.g = LOCK.recast(c.g, ['x', 'y']); } }],
    gen: {
      stage: 12, amount: 'range',
      place(ctx, k) { for (const i of ctx.take(k)) ctx.grid[i] = LOCK.recast(ctx.grid[i], ['x', 'y']); },
      matters: (lv, a, h) => h.dead({ ...lv, grid: lv.grid.map((r) => r.replace(/x/g, 'B').replace(/y/g, 'W')) }),   // unsolvable if they were pinned
    },
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
