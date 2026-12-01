// Tunnel: two cells with the same round hole count as neighbours, however far apart.
// In "extra" a tunnel is two cells with the same letter: P or Q.
(function (g) {
  const LOCK = g.LOCK || require('../lock.js');
  const LETTERS = 'PQ';
  const HOLES = ['<circle cx="50" cy="50" r="15"/><circle class="in" cx="50" cy="50" r="6"/>', '<circle cx="50" cy="50" r="15"/><path class="in" d="M41 50h18"/>'];
  const is = (L, i) => L.lockOf[i] < 0 && LETTERS.includes(L.extras[i]);
  LOCK.block({
    id: 'tunnel', name: 'Tunnel',
    chars: { extra: LETTERS },
    rule: 'Two cells with the same round hole are joined by a tunnel: they count as neighbours, however far apart.',
    has: (L) => L.tunnel.some((t) => t >= 0),
    owns: is,
    parse(L) {
      L.tunnel = new Array(L.n).fill(-1);   // the far end
      const first = {};
      L.extras.forEach((ch, i) => {
        if (!is(L, i)) return;
        if (first[ch] === undefined) { first[ch] = i; return; }
        const j = first[ch];
        if (L.tunnel[j] >= 0) return;
        L.tunnel[i] = j; L.tunnel[j] = i;
        if (!L.nb[i].includes(j)) { L.nb[i].push(j); L.nb[j].push(i); }
      });
    },
    check(L, bad) {
      for (const ch of LETTERS) {
        const at = L.extras.map((e, i) => i).filter((i) => is(L, i) && L.extras[i] === ch);
        if (at.length && at.length !== 2) bad.push('A tunnel has two ends: hole "' + ch + '" is on ' + at.length + ' cell' + (at.length > 1 ? 's' : '') + '.');
        if (at.some((i) => !((L.cell >> i) & 1))) bad.push('A tunnel must end on colored cells.');
      }
    },
    deco: (L, i) => (is(L, i) ? '<svg class="deco hole" viewBox="0 0 100 100">' + HOLES[LETTERS.indexOf(L.extras[i])] + '</svg>' : ''),
    css: '.deco.hole { fill: var(--bi); stroke: none; } .cell.white .deco.hole { fill: var(--wi); }' +
      '.deco.hole .in { fill: var(--bf); stroke: var(--bf); stroke-width: 6; transition: inherit; } .cell.white .deco.hole .in { fill: var(--wf); stroke: var(--wf); }',
    tools: [...LETTERS].map((ch, t) => ({ id: 'tunnel-' + ch, label: 'Tunnel ' + ['dot', 'bar'][t],
      apply(c) { if (LOCK.pairs.some((p) => p.includes(c.g))) { c.m = '.'; c.e = ch; } } })),
    gen: {
      stage: 31, amount: 'range',
      place(ctx, k) { for (let t = Math.min(k, LETTERS.length); t > 0; t--) for (const i of ctx.take(2)) { ctx.extra[i] = LETTERS[t - 1]; if (ctx.R.rnd() < 0.3) ctx.grid[i] = LOCK.recast(ctx.grid[i], ['b', 'w']); } },
      matters: (lv, a, h) => h.dead(h.without(lv, LETTERS)),   // unsolvable without the tunnels
    },
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
