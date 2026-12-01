// Counting lock: opens only when its group has exactly the number of cells written on it.
// In "mark" the lock is written as its number in base 36: 1-9, then a = 10 ... z = 35.
(function (g) {
  const LOCK = g.LOCK || require('../lock.js');
  LOCK.block({
    id: 'count', name: 'Counting lock',
    chars: { mark: '123456789abcdefghijklmnopqrstuvwxyz' },
    rule: 'A lock with a number opens only when its group has exactly that many cells. It shows "now / needed".',
    has: (L) => L.need.some(Boolean),
    parse(L) {
      L.need = L.lockAt.map((i) => (L.marks[i] === 'L' ? 0 : parseInt(L.marks[i], 36)));
      L.needMsg = L.need.map((n) => 'This lock needs a group of exactly ' + n + ' cells.');
      if (L.need.some(Boolean)) L.blockers.push((L, col, meta, k, size) => (L.need[k] && size !== L.need[k] ? L.needMsg[k] : ''));
    },
    check(L, bad) { if (L.need.some((n) => n > L.n)) bad.push('A counting lock asks for more cells than the board has.'); },
    label: (L, st, k, gr) => (L.need[k] ? gr.size + ' / ' + L.need[k] : ''),
    tools: [{ id: 'count', label: 'Counting lock', arg: { label: 'Group size', min: 1, max: 30, value: 4 },
      apply(c, size) { if (LOCK.pairs.some((p) => p.includes(c.g))) c.m = Math.max(1, Math.min(35, size | 0)).toString(36); } }],
    gen: {
      stage: 50, amount: 'count',
      // the wanted size starts at the group's present size or a little above it
      place(ctx, k) {
        const L = LOCK.parse(ctx.level()), st = LOCK.start(L);
        ctx.R.shuffle(ctx.locks.slice()).slice(0, k).forEach((i) => { ctx.mark[i] = Math.min(35, LOCK.group(L, st.col, L.lockOf[i]).size + ctx.R.ri(5)).toString(36); });
      },
      required: (L, a, opens) => a.sol.length > opens.length,   // some flips are needed before the locks
      mutate(m, R) {
        const at = m.map((ch, i) => i).filter((i) => m[i] !== '.' && m[i] !== 'L');
        if (at.length) { const i = at[R.ri(at.length)]; m[i] = Math.min(35, Math.max(1, parseInt(m[i], 36) + (R.ri(2) ? 1 : -1))).toString(36); }
      },
    },
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
