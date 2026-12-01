// The core rules of Lock: cells, colors, locks and groups. Every special block lives in its own file in js/blocks/
// and plugs in here through LOCK.block(); see js/blocks/README.md for what a block file may contain.
//
// A level is three text grids of the same shape, one character per cell:
//   grid   b w free cells (black, white); blocks add more kinds of cell
//   mark   . nothing, L lock; blocks add more kinds of lock mark
//   extra  (optional) . nothing; blocks add marks that sit on top of a cell or a lock
// The page draws the two colors swapped (data "black" appears white), so the player's goal is "all white".
//
// A position is { col, meta }. Bit i of col is set when cell i is white. The low 5 bits of meta say which locks are
// still closed; blocks reserve further bits of meta for their own state with L.reserve().
(function (g) {
  const LOCK = (g.LOCK = {
    MAX_CELLS: 30, MAX_LOCKS: 5, MAX_META: 21,
    blocks: [],
    pairs: [['b', 'w']],             // [black, white] characters of each kind of colored cell
    chars: { grid: 'bw', mark: '.L', extra: '.' },
    block(b) {
      LOCK.blocks.push(b);
      for (const layer in b.chars || {}) LOCK.chars[layer] += b.chars[layer];
      if (b.colors) LOCK.pairs.push(b.colors);
    },
    get(id) { return LOCK.blocks.find((b) => b.id === id); },
    isWhite: (ch) => LOCK.pairs.some((p) => p[1] === ch),
    // the same color as ch, but as the kind of cell given by pair, e.g. recast('W', ['b', 'w']) is 'w'
    recast: (ch, pair) => pair[LOCK.isWhite(ch) ? 1 : 0],
    swapColor(ch) { const p = LOCK.pairs.find((q) => q.includes(ch)); return p ? p[p[0] === ch ? 1 : 0] : ch; },

    parse(L) {
      if (L._ok) return L;
      L.rows = L.grid.length; L.cols = L.grid[0].length; L.n = L.rows * L.cols;
      L.kind = L.grid.join('').split('');
      L.marks = L.mark.join('').split('');
      L.extras = (L.extra ? L.extra.join('') : '.'.repeat(L.n)).split('');
      L.lockAt = []; L.lockOf = new Array(L.n).fill(-1); L.type = [];
      L.marks.forEach((ch, i) => { if (ch !== '.') { L.lockOf[i] = L.lockAt.length; L.lockAt.push(i); L.type.push(L.extras[i] === '.' ? '' : L.extras[i]); } });
      L.nb = L.kind.map((_, i) => {
        const r = (i / L.cols) | 0, c = i % L.cols, o = [];
        if (r > 0) o.push(i - L.cols); if (r < L.rows - 1) o.push(i + L.cols); if (c > 0) o.push(i - 1); if (c < L.cols - 1) o.push(i + 1);
        return o;
      });
      // What blocks may change while they parse:
      L.cell = L.n >= 32 ? -1 : (1 << L.n) - 1;   // bit i: cell i has a color and must end white
      L.pass = 0;                                  // bit i: groups run through cell i whatever their color
      L.fixed = 0;                                 // bit i: cell i never flips by hand
      L.flipCol = L.kind.map((_, i) => 1 << i);    // what a hand flip of cell i toggles in col
      L.flipMeta = new Array(L.n).fill(0);         // and what it sets in meta
      L.meta0 = 0;                                 // block bits that are set at the start
      L.bits = LOCK.MAX_LOCKS;
      L.reserve = (count) => { const at = L.bits; L.bits += count; return at; };
      L.veto = [];      // (L, col, meta, i, held) => '' or why cell i cannot be flipped now
      L.blockers = [];  // (L, col, meta, k, size) => '' or why lock k cannot open now
      L.spread = [];    // (L, col, k, mask) => mask: the cells that flip when lock k opens
      L.after = [];     // (L, meta, k, next) => meta after lock k has opened (next: lock k removed)
      for (const b of LOCK.blocks) if (b.parse) b.parse(L);
      L._ok = true;
      return L;
    },
    // problems that make a level unusable, as sentences; an empty list means it can be parsed and played
    check(lv) {
      const bad = [], rows = lv.grid;
      if (!Array.isArray(rows) || !rows.length || !rows[0]) return ['The level has no cells.'];
      for (const layer of ['grid', 'mark', 'extra']) {
        const a = lv[layer];
        if (layer === 'extra' && !a) continue;
        if (!Array.isArray(a) || a.length !== rows.length || a.some((r) => typeof r !== 'string' || r.length !== rows[0].length)) return ['"' + layer + '" does not have the same shape as the board.'];
        const odd = [...new Set(a.join('').split('').filter((ch) => !LOCK.chars[layer].includes(ch)))];
        if (odd.length) bad.push('Unknown character in "' + layer + '": ' + odd.join(' '));
      }
      if (bad.length) return bad;
      if (rows.length * rows[0].length > LOCK.MAX_CELLS) return ['A board can have at most ' + LOCK.MAX_CELLS + ' cells.'];
      const L = LOCK.parse(JSON.parse(JSON.stringify({ grid: lv.grid, mark: lv.mark, extra: lv.extra })));
      if (L.lockAt.length > LOCK.MAX_LOCKS) bad.push('A level can have at most ' + LOCK.MAX_LOCKS + ' locks.');
      if (L.lockAt.some((i) => !((L.cell >> i) & 1))) bad.push('A lock must sit on a colored cell.');
      if (L.bits > LOCK.MAX_META) bad.push('Too many cracked cells and double locks together (at most ' + (LOCK.MAX_META - LOCK.MAX_LOCKS) + ').');
      L.extras.forEach((ch, i) => { if (ch !== '.' && !LOCK.blocks.some((b) => b.owns && b.owns(L, i))) bad.push('The mark "' + ch + '" in row ' + (((i / L.cols) | 0) + 1) + ', column ' + (i % L.cols + 1) + ' does not belong on that cell.'); });
      for (const b of LOCK.blocks) if (b.check) b.check(L, bad);
      return bad;
    },
    start(L) {
      let col = 0;
      L.kind.forEach((k, i) => { if (LOCK.isWhite(k)) col |= 1 << i; });
      return { col, meta: ((1 << L.lockAt.length) - 1) | L.meta0 };
    },
    closed: (st, k) => ((st.meta >> k) & 1) === 1,
    // cells of the same color joined to lock k
    group(L, col, k) {
      const s = L.lockAt[k], c = (col >> s) & 1, q = [s]; let seen = 1 << s, mask = 1 << s, size = 1;
      for (let h = 0; h < q.length; h++) for (const j of L.nb[q[h]]) {
        if ((seen >> j) & 1) continue;
        if ((L.pass >> j) & 1) { seen |= 1 << j; q.push(j); }
        else if (((col >> j) & 1) === c) { seen |= 1 << j; mask |= 1 << j; size++; q.push(j); }
      }
      return { mask, size };
    },
    // every cell held by a closed lock
    held(L, st) { let m = 0; for (let k = 0; k < L.lockAt.length; k++) if ((st.meta >> k) & 1) m |= LOCK.group(L, st.col, k).mask; return m; },
    // '' when cell i can be flipped by hand, else the reason (a single space for something that is not a cell)
    whyNot(L, st, i, held) {
      if (!((L.cell >> i) & 1)) return ' ';
      if ((held >> i) & 1) return 'A lock is holding this cell.';
      for (const v of L.veto) { const r = v(L, st.col, st.meta, i, held); if (r) return r; }
      return (L.fixed >> i) & 1 ? 'This cell is pinned.' : '';
    },
    canFlip: (L, st, i, held) => !LOCK.whyNot(L, st, i, held),
    flip: (L, st, i) => ({ col: st.col ^ L.flipCol[i], meta: st.meta | L.flipMeta[i] }),
    // '' when lock k can open now, else the reason ('gone' when it is already open)
    blocked(L, st, k, gr) {
      if (!((st.meta >> k) & 1)) return 'gone';
      const size = (gr || LOCK.group(L, st.col, k)).size;
      for (const f of L.blockers) { const r = f(L, st.col, st.meta, k, size); if (r) return r; }
      return '';
    },
    open(L, st, k) {
      const gr = LOCK.group(L, st.col, k);
      if (LOCK.blocked(L, st, k, gr)) return null;
      let mask = gr.mask, meta = st.meta & ~(1 << k);
      for (const f of L.spread) mask = f(L, st.col, k, mask);
      for (const f of L.after) meta = f(L, st.meta, k, meta);
      return { col: st.col ^ mask, meta };
    },
    won: (L, st) => st.col === 0,
  });
  if (typeof module !== 'undefined') module.exports = LOCK;
})(typeof globalThis !== 'undefined' ? globalThis : this);
