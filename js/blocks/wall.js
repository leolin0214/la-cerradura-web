// Wall: a gap in the board. Nothing is drawn there and groups do not cross it.
(function (g) {
  const LOCK = g.LOCK || require('../lock.js');
  LOCK.block({
    id: 'wall', name: 'Wall',
    chars: { grid: '#' },
    has: (L) => L.kind.includes('#'),
    parse(L) {
      L.kind.forEach((k, i) => {
        if (k !== '#') return;
        L.cell &= ~(1 << i);
        for (const j of L.nb[i]) L.nb[j] = L.nb[j].filter((x) => x !== i);
        L.nb[i] = [];
      });
    },
    cls: (L, st, i) => (L.kind[i] === '#' ? 'wall' : ''),
    css: '.cell.wall { cursor: default; } .cell.wall .tile { opacity: 0; }',
    tools: [{ id: 'wall', label: 'Wall', apply(c) { c.g = '#'; c.m = '.'; c.e = '.'; } }],
    gen: { stage: 10, amount: 'range', place(ctx, k) { for (const i of ctx.take(k)) ctx.grid[i] = '#'; } },
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
