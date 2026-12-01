// Blast lock: opening it flips its group and also every cell that touches the group.
// In "extra" it is an X on the lock's cell.
(function (g) {
  const LOCK = g.LOCK || require('../lock.js');
  LOCK.block({
    id: 'blast', name: 'Blast lock',
    chars: { extra: 'X' },
    rule: 'A lock with a spark in its body is a blast lock: opening it flips its group and also every cell that touches the group.',
    has: (L) => L.type.includes('X'),
    owns: (L, i) => L.lockOf[i] >= 0 && L.extras[i] === 'X',
    parse(L) {
      if (L.type.includes('X')) L.spread.push((L, col, k, mask) => {
        if (L.type[k] !== 'X') return mask;
        let out = mask;
        for (let i = 0; i < L.n; i++) if ((mask >> i) & 1) for (const j of L.nb[i]) out |= 1 << j;
        return out & L.cell;
      });
    },
    // its own padlock: a burst cut out of the body
    pad: (L, k) => (L.type[k] === 'X' ? '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round"><path d="M7.5 11V7.5a4.5 4.5 0 0 1 9 0V11"/>' +
      '<path fill="currentColor" fill-rule="evenodd" stroke="none" d="M6.7 9.7h10.6a3 3 0 0 1 3 3v6.6a3 3 0 0 1-3 3H6.7a3 3 0 0 1-3-3v-6.6a3 3 0 0 1 3-3zM12 11.6l1.2 3.2 3.2 1.2-3.2 1.2-1.2 3.2-1.2-3.2-3.2-1.2 3.2-1.2z"/></svg>' : ''),
    tools: [{ id: 'blast', label: 'Blast lock', apply(c) { if (LOCK.pairs.some((p) => p.includes(c.g))) { if (c.m === '.') c.m = 'L'; c.e = 'X'; } } }],
    gen: {
      stage: 22, amount: 'count',
      place(ctx, k) { for (const i of ctx.untyped.splice(0, k)) ctx.extra[i] = 'X'; },
      matters: (lv, a, h) => h.dead(h.without(lv, 'X')),   // unsolvable as a plain lock
    },
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
