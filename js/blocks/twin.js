// Twins: two free cells with the same shape. Flipping one by hand flips the other; while a lock holds either,
// neither can be flipped. In "extra" a pair is two cells with the same letter: a, b or c.
(function (g) {
  const LOCK = g.LOCK || require('../lock.js');
  const LETTERS = 'abc';
  const SHAPES = ['<path d="M50 34 66 62H34z"/>', '<rect x="37" y="37" width="26" height="26"/>', '<path d="M50 32 68 50 50 68 32 50z"/>'];
  const is = (L, i) => L.lockOf[i] < 0 && LETTERS.includes(L.extras[i]);
  LOCK.block({
    id: 'twin', name: 'Twins',
    chars: { extra: LETTERS },
    rule: 'Two cells with the same outlined shape are twins: flipping one by hand flips the other too. While a lock holds either of them, neither can be flipped.',
    has: (L) => L.twin.some((t) => t >= 0),
    owns: is,
    parse(L) {
      L.twin = new Array(L.n).fill(-1);   // the cell that flips together with this one
      const first = {};
      L.extras.forEach((ch, i) => {
        if (!is(L, i)) return;
        if (first[ch] === undefined) { first[ch] = i; return; }
        const j = first[ch];
        if (L.twin[j] >= 0) return;
        L.twin[i] = j; L.twin[j] = i; L.flipCol[i] |= 1 << j; L.flipCol[j] |= 1 << i;
      });
      if (L.twin.some((t) => t >= 0)) L.veto.push((L, col, meta, i, held) => (L.twin[i] >= 0 && (held >> L.twin[i]) & 1 ? 'A lock is holding its twin.' : ''));
    },
    check(L, bad) {
      for (const ch of LETTERS) {
        const at = L.extras.map((e, i) => i).filter((i) => is(L, i) && L.extras[i] === ch);
        if (at.length && at.length !== 2) bad.push('Twins come in pairs: shape "' + ch + '" is on ' + at.length + ' cell' + (at.length > 1 ? 's' : '') + '.');
        if (at.some((i) => L.kind[i] !== 'b' && L.kind[i] !== 'w')) bad.push('Twins must be free cells.');
      }
    },
    deco: (L, i) => (is(L, i) ? '<svg class="deco twin" viewBox="0 0 100 100">' + SHAPES[LETTERS.indexOf(L.extras[i])] + '</svg>' : ''),
    tools: [...LETTERS].map((ch, t) => ({ id: 'twin-' + ch, label: 'Twin ' + ['triangle', 'square', 'diamond'][t],
      apply(c) { if (LOCK.pairs.some((p) => p.includes(c.g))) { c.g = LOCK.recast(c.g, ['b', 'w']); c.m = '.'; c.e = ch; } } })),
    gen: {
      stage: 30, amount: 'range',
      place(ctx, k) { for (let t = Math.min(k, LETTERS.length); t > 0; t--) for (const i of ctx.take(2)) { ctx.grid[i] = LOCK.recast(ctx.grid[i], ['b', 'w']); ctx.extra[i] = LETTERS[t - 1]; } },
      // unsolvable if the twins were two pinned cells
      matters: (lv, a, h) => h.dead({ ...lv, grid: lv.grid.map((r, y) => r.replace(/./g, (ch, x) => (LETTERS.includes(lv.extra[y][x]) ? LOCK.recast(ch, ['B', 'W']) : ch))), extra: h.without(lv, LETTERS).extra }),
    },
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
