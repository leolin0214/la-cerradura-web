// Double lock: must be opened twice. The first time its group flips and the lock stays in place.
// In "extra" it is a D on the lock's cell. Each double lock keeps one bit of the position: set until its first opening.
(function (g) {
  const LOCK = g.LOCK || require('../lock.js');
  LOCK.block({
    id: 'double', name: 'Double lock',
    chars: { extra: 'D' },
    rule: 'A lock marked ×2 has to be opened twice. The first time its group flips and the lock stays, holding whatever group it now belongs to.',
    has: (L) => L.type.includes('D'),
    owns: (L, i) => L.lockOf[i] >= 0 && L.extras[i] === 'D',
    parse(L) {
      L.twice = L.type.map((t) => (t === 'D' ? 1 << L.reserve(1) : 0));   // the lock's bit in meta, or 0
      for (const b of L.twice) L.meta0 |= b;
      if (L.type.includes('D')) L.after.push((L, meta, k, next) => (meta & L.twice[k] ? (next | (1 << k)) & ~L.twice[k] : next));
    },
    label: (L, st, k) => (st.meta & L.twice[k] ? '×2' : ''),
    tools: [{ id: 'double', label: 'Double lock', apply(c) { if (LOCK.pairs.some((p) => p.includes(c.g))) { if (c.m === '.') c.m = 'L'; c.e = 'D'; } } }],
    gen: {
      stage: 21, amount: 'count',
      place(ctx, k) { for (const i of ctx.untyped.splice(0, k)) ctx.extra[i] = 'D'; },
      required: (L, a, opens) => L.type.some((t, k) => t === 'D' && opens.filter((o) => o === k).length === 2),   // the shortest way opens one twice
    },
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
