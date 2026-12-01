// Shade lock: opens only while its own cell has the color of its dot.
// In "extra" it is an S (opens while the cell is black in the data, drawn white) or an M (the other color).
(function (g) {
  const LOCK = g.LOCK || require('../lock.js');
  const is = (L, i) => L.lockOf[i] >= 0 && (L.extras[i] === 'S' || L.extras[i] === 'M');
  LOCK.block({
    id: 'shade', name: 'Shade lock',
    chars: { extra: 'SM' },
    rule: 'A lock with a dot is a shade lock: it opens only while its own cell has the color of the dot.',
    has: (L) => L.type.includes('S') || L.type.includes('M'),
    owns: is,
    parse(L) {
      if (!this.has(L)) return;
      L.blockers.push((L, col, meta, k) => {
        const t = L.type[k], white = (col >> L.lockAt[k]) & 1;
        return t === 'S' && white ? 'This lock opens only while it is white.' : t === 'M' && !white ? 'This lock opens only while it is black.' : '';
      });
    },
    badge: (L, k) => (L.type[k] === 'S' ? '<i class="dot light"></i>' : L.type[k] === 'M' ? '<i class="dot dark"></i>' : ''),
    css: '.padlock .dot { width: 22%; height: 22%; max-width: 13px; max-height: 13px; border-radius: 50%; border: 2px solid currentColor; margin-top: 2px; }' +
      '.padlock .dot.light { background: var(--wf); } .padlock .dot.dark { background: var(--bf); }',
    tools: [['S', 'white'], ['M', 'black']].map(([ch, color]) => ({ id: 'shade-' + ch, label: 'Shade lock (' + color + ')',
      apply(c) { if (LOCK.pairs.some((p) => p.includes(c.g))) { if (c.m === '.') c.m = 'L'; c.e = ch; } } })),
    gen: {
      stage: 23, amount: 'count',
      place(ctx, k) { for (const i of ctx.untyped.splice(0, k)) ctx.extra[i] = 'SM'[ctx.R.ri(2)]; },
      // it matters when it starts in the wrong color (another lock has to recolor it), or when the level is shorter without the rule
      matters(lv, a, h) {
        const L = LOCK.parse(h.copy(lv)), st = LOCK.start(L);
        if (L.type.some((t, k) => (t === 'S' || t === 'M') && LOCK.blocked(L, st, k))) return true;
        const b = h.analyze(h.without(lv, 'SM'));
        return !b || b.moves < a.moves;
      },
    },
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
