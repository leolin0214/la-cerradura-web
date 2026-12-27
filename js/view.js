// Draws a level and plays it. Used by the game (js/app.js) and by the editor (js/editor.js).
//   const p = LOCK.player(boardElement, { say(text), shake, changed(player) })
//   p.load(level, { enter, cell })   p.tap(cell)   p.move(['flip', cell] | ['open', lock])   p.undo()   p.reset()
// The core draws the tile, the held bar and the padlock; everything else comes from the blocks' draw parts
// (a block may give its locks their own padlock icon with `pad`).
(function () {
  const PAD = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round"><path d="M7.5 11V7.5a4.5 4.5 0 0 1 9 0V11"/><rect x="5" y="11" width="14" height="10" rx="2" fill="currentColor"/></svg>';
  const tile = () => '<svg class="tile" viewBox="0 0 100 100"><rect class="border" x="5" y="5" width="90" height="90" rx="5"/><rect class="fill" x="17" y="17" width="66" height="66" rx="4"/>' +
    LOCK.blocks.map((b) => b.tile || '').join('') + '<path class="cross" d="M11 11 89 89"/></svg>';
  const style = document.createElement('style');
  style.textContent = LOCK.blocks.map((b) => (b.css ? '/* ' + b.id + ' */ ' + b.css : '')).join('\n');
  document.head.appendChild(style);
  LOCK.icon = (d) => '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round">' + d + '</svg>';
  // the rules that apply to a level, as sentences
  LOCK.rulesFor = (L) => ['Make every cell white. Tap a cell to flip it between black and white.',
    'A lock holds its group: every cell of its own color that is joined to it. Held cells carry a diagonal bar and cannot be flipped.',
    'Double-tap a lock to open it: its whole group flips color and the lock is gone for good. A cell that joins a group is held too, so groups only grow.',
    ...LOCK.blocks.filter((b) => b.rule && b.has(L)).map((b) => b.rule)];

  LOCK.player = function (board, on = {}) {
    const p = { L: null, st: null, hist: [], cells: [] };
    let lastTap = [-1, 0];
    function build(opts) {
      const L = p.L;
      let h = '<div class="grid' + (opts.enter ? ' enter' : '') + '" style="--cell:' + opts.cell + 'px;grid-template-columns:repeat(' + L.cols + ',var(--cell))">';
      for (let i = 0; i < L.n; i++) {
        const k = L.lockOf[i];
        let inner = tile() + LOCK.blocks.map((b) => (b.deco ? b.deco(L, i) : '')).join('');
        if (L.lab) inner += LOCK.labView.tile(PAD);
        else if (k >= 0) inner += '<span class="padlock">' + (LOCK.blocks.map((b) => (b.pad ? b.pad(L, k) : '')).find(Boolean) || PAD) + '<span class="num"></span>' + LOCK.blocks.map((b) => (b.badge ? b.badge(L, k) : '')).join('') + '</span>';
        h += '<div class="cell" data-i="' + i + '" style="--in:' + (((i / L.cols) | 0) + i % L.cols) * 40 + 'ms">' + inner + '</div>';
      }
      board.innerHTML = h + '</div>';
      p.cells = [...board.querySelectorAll('.cell')];
      if (opts.enter) { const g = board.firstChild; setTimeout(() => g.classList.remove('enter'), (L.rows + L.cols) * 40 + 420); }
    }
    // grid distance from the tapped cell, so changes ripple outward from it
    function dist(from) {
      const L = p.L, d = new Array(L.n).fill(0); if (from === -1) return d;
      if (from === -2) return d.map((_, i) => (((i / L.cols) | 0) + i % L.cols) * 0.6); // retry: sweep from the top-left corner
      d.fill(-1); d[from] = 0; const q = [from];
      for (let h = 0; h < q.length; h++) for (const j of L.nb[q[h]]) if (d[j] < 0) { d[j] = d[q[h]] + 1; q.push(j); }
      return d.map((v) => Math.max(v, 0));
    }
    // from: the cell the change starts at, -1 for no animation, -2 for the retry sweep
    p.render = function (from) {
      const L = p.L, st = p.st, lab = L.lab && LOCK.labView;
      const held = (lab || LOCK).held(L.lab || L, st), d = dist(from), popped = [];
      for (let i = 0; i < L.n; i++) {
        const k = L.lockOf[i], closed = k >= 0 && LOCK.closed(st, k), el = p.cells[i];
        let cls = 'cell';
        for (const b of LOCK.blocks) { const c = b.cls && b.cls(L, st, i); if (c) cls += ' ' + c; }
        if (lab) cls += lab.decorate(L.lab, st, i, held, el);
        else if ((L.cell >> i) & 1) {
          if (!((st.col >> i) & 1)) cls += ' white'; // shown inverted: the level data's "black" is drawn white, so the goal reads "all white"
          if ((held >> i) & 1) cls += ' locked';
          if (closed) cls += ' lock';
          if (k >= 0) {
            const pad = el.lastChild;
            if (closed) {
              const gr = LOCK.group(L, st.col, k);
              pad.className = 'padlock' + (LOCK.blocked(L, st, k, gr) ? ' off' : '');
              pad.querySelector('.num').textContent = LOCK.blocks.map((b) => (b.label ? b.label(L, st, k, gr) : '')).filter(Boolean).join('  ');
            } else { pad.className = 'padlock gone'; cls += ' opened'; }
          }
        }
        const was = el.dataset.s;
        if (was !== cls) {
          el.style.setProperty('--d', 'calc(var(--step) * ' + d[i] + ')');
          if (from !== -1 && was && was.includes(' white') !== cls.includes(' white')) popped.push(el);
          el.className = el.dataset.s = cls;
        }
      }
      if (popped.length) { void board.offsetWidth; popped.forEach((el) => el.classList.add('pop')); }
      if (on.changed) on.changed(p);
    };
    p.load = function (level, opts = {}) {
      p.L = LOCK.parse(level); p.st = p.L.lab?.start || LOCK.start(p.L); p.hist = []; lastTap = [-1, 0];
      build({ enter: !!opts.enter, cell: opts.cell || 96 }); p.render(-1);
    };
    p.won = () => p.L.lab ? LOCK.labView.won(p.L.lab, p.st) : LOCK.won(p.L, p.st);
    const say = (t) => { if (on.say && !p.won()) on.say(t); };
    p.shake = (i) => { const el = p.cells[i]; el.classList.remove('shake'); void el.offsetWidth; el.classList.add('shake'); };
    // a move given by the solver; false when the rules do not allow it
    p.move = function ([what, x]) {
      const L = p.L, lab = L.lab && LOCK.labView;
      const i = what === 'open' ? (lab ? lab.anchor(L.lab.locks[x], p.st) : L.lockAt[x]) : x;
      const ns = lab ? lab.move(L.lab, p.st, what === 'open' ? 'lock' : 'flip', x) :
        what === 'open' ? LOCK.open(L, p.st, x) : LOCK.canFlip(L, p.st, x, LOCK.held(L, p.st)) ? LOCK.flip(L, p.st, x) : null;
      if (!ns) return false;
      p.hist.push([p.st, i]); p.st = ns; p.render(i); return true;
    };
    p.tap = function (i) {
      const L = p.L;
      if (p.won()) return;
      const lab = L.lab && LOCK.labView, k = lab ? lab.lockAt(L.lab, p.st, i) : L.lockOf[i], now = Date.now();
      if (k >= 0 && (lab || LOCK.closed(p.st, k))) {
        if (lastTap[0] !== i || now - lastTap[1] > 500) { lastTap = [i, now]; return say(lab ? lab.lockHint(p.st, k) : 'Double-tap the lock to open it.'); }
        lastTap = [-1, 0];
        if (!p.move(['open', k])) { p.shake(i); say(lab ? 'The lock’s claims are not met.' : LOCK.blocked(L, p.st, k)); }
        return;
      }
      lastTap = [-1, 0];
      const why = lab ? lab.flipHint(L.lab, p.st, i) : LOCK.whyNot(L, p.st, i, LOCK.held(L, p.st));
      if (why) { if (why !== ' ') { say(why); p.shake(i); } return; }
      p.move(['flip', i]);
    };
    p.undo = () => { if (p.hist.length) { const h = p.hist.pop(); p.st = h[0]; p.render(h[1]); } };
    p.reset = () => { if (p.hist.length) { p.st = p.L.lab?.start || LOCK.start(p.L); p.hist = []; p.render(-2); } };
    board.addEventListener('click', (e) => { const c = e.target.closest('.cell'); if (c && on.tap) on.tap(+c.dataset.i, e); });
    return p;
  };
})();
