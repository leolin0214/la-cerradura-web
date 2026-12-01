// Pinned cell: never flips by hand; only an opening lock can change it.
(function (g) {
  const LOCK = g.LOCK || require('../lock.js');
  LOCK.block({
    id: 'pin', name: 'Pinned cell',
    chars: { grid: 'BW' }, colors: ['B', 'W'],
    rule: 'A striped cell is pinned: you can never flip it by hand. Only an opening lock can change it.',
    has: (L) => L.kind.some((k) => k === 'B' || k === 'W'),
    parse(L) { L.kind.forEach((k, i) => { if (k === 'B' || k === 'W') L.fixed |= 1 << i; }); },
    cls: (L, st, i) => (L.kind[i] === 'B' || L.kind[i] === 'W' ? 'pin' : ''),
    tile: '<path class="stripes" d="m20 80 60-60M15 50l35-35M85 50 50 85"/>',
    css: '.tile .stripes { fill: none; stroke-linecap: round; opacity: 0; stroke: var(--bb); stroke-width: 10; }' +
      '.cell.white .stripes { stroke: var(--wb); } .cell.pin .stripes { opacity: 1; } .cell.lock .stripes { opacity: 0; }',
    tools: [{ id: 'pin', label: 'Pinned', apply(c) { if (LOCK.pairs.some((p) => p.includes(c.g))) c.g = LOCK.recast(c.g, ['B', 'W']); } }],
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
