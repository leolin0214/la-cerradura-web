// Bridge: joins the cells around it into one group whatever their color. It has no color and never needs painting.
(function (g) {
  const LOCK = g.LOCK || require('../lock.js');
  LOCK.block({
    id: 'bridge', name: 'Bridge',
    chars: { grid: '=' },
    rule: 'A grey ring is a bridge: it joins the cells around it into one group whatever their color, and never needs painting.',
    has: (L) => L.kind.includes('='),
    parse(L) { L.kind.forEach((k, i) => { if (k === '=') { L.cell &= ~(1 << i); L.pass |= 1 << i; } }); },
    cls: (L, st, i) => (L.kind[i] === '=' ? 'bridge' : ''),
    tile: '<circle class="ring" cx="50" cy="50" r="17"/>',
    css: '.tile .ring { fill: none; stroke: var(--dim); stroke-width: 7; opacity: 0; } .cell.bridge { cursor: default; }' +
      '.cell.bridge .ring { opacity: 1; } .cell.bridge .border, .cell.bridge .fill { opacity: 0; }',
    tools: [{ id: 'bridge', label: 'Bridge', apply(c) { c.g = '='; c.m = '.'; c.e = '.'; } }],
    gen: {
      stage: 11, amount: 'range',
      place(ctx, k) { for (const i of ctx.take(k)) ctx.grid[i] = '='; },
      matters: (lv, a, h) => h.dead({ ...lv, grid: lv.grid.map((r) => r.replace(/=/g, '#')) }),   // unsolvable with walls instead
    },
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
