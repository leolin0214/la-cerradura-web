// Draws a level and plays it. Used by the game (js/app.js) and by the editor (js/editor.js).
//   const p = LOCK.player(boardElement, { locks, say(text), changed(player) })
//   p.load(level, { enter, cell })   p.tap(cell)   p.move(['flip', cell] | ['open', lock])   p.undo()   p.reset()
// The core draws the tile and the padlock; everything else comes from the blocks' draw parts
// (a block may give its locks their own padlock icon with `pad`).
(function () {
  const PAD = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round"><path d="M7.5 11V7.5a4.5 4.5 0 0 1 9 0V11"/><rect x="5" y="11" width="14" height="10" rx="2" fill="currentColor"/></svg>';
  const tile = () => '<svg class="tile" viewBox="0 0 100 100"><rect class="border" x="5" y="5" width="90" height="90" rx="5"/><rect class="fill" x="17" y="17" width="66" height="66" rx="4"/>' +
    LOCK.blocks.map((b) => b.tile || '').join('') + '</svg>';
  const lockLetter = (k) => String.fromCharCode(65 + k);
  const style = document.createElement('style');
  style.textContent = LOCK.blocks.map((b) => (b.css ? '/* ' + b.id + ' */ ' + b.css : '')).join('\n');
  document.head.appendChild(style);
  LOCK.icon = (d) => '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round">' + d + '</svg>';
  // the rules that apply to a level, as sentences
  LOCK.rulesFor = (L) => ['Make every cell white. Locks don’t hold tiles: tap any unpinned tile to flip it, even one with a lock.',
    'Use the matching Open button to open a lock and flip its connected same-color group. Best counts hand flips and lock openings.',
    ...LOCK.blocks.filter((b) => b.rule && b.has(L)).map((b) => b.rule)];

  LOCK.player = function (board, on = {}) {
    const p = { L: null, st: null, hist: [], cells: [] };
    let lockButtons = [];
    function build(opts) {
      const L = p.L;
      let h = '<div class="grid' + (opts.enter ? ' enter' : '') + '" style="--cell:' + opts.cell + 'px;grid-template-columns:repeat(' + L.cols + ',var(--cell))">';
      for (let i = 0; i < L.n; i++) {
        const k = L.lockOf[i];
        let inner = tile() + LOCK.blocks.map((b) => (b.deco ? b.deco(L, i) : '')).join('');
        if (k >= 0) inner += '<span class="padlock">' + (LOCK.blocks.map((b) => (b.pad ? b.pad(L, k) : '')).find(Boolean) || PAD) + '<span class="num"></span>' + LOCK.blocks.map((b) => (b.badge ? b.badge(L, k) : '')).join('') + '</span>';
        h += '<div class="cell" data-i="' + i + '" style="--in:' + (((i / L.cols) | 0) + i % L.cols) * 40 + 'ms">' + inner + '</div>';
      }
      board.innerHTML = h + '</div>';
      p.cells = [...board.querySelectorAll('.cell')];
      if (on.locks) {
        lockButtons = L.lockAt.map((i, k) => {
          const button = document.createElement('button');
          button.type = 'button';
          button.dataset.openCell = i;
          button.onclick = () => p.move(['open', k]);
          return button;
        });
        on.locks.replaceChildren(...lockButtons);
        on.locks.hidden = !lockButtons.length;
      }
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
      const L = p.L, st = p.st, won = p.won(), d = dist(from), popped = [];
      for (let i = 0; i < L.n; i++) {
        const k = L.lockOf[i], closed = k >= 0 && LOCK.closed(st, k), el = p.cells[i];
        let cls = 'cell';
        for (const b of LOCK.blocks) { const c = b.cls && b.cls(L, st, i); if (c) cls += ' ' + c; }
        if ((L.cell >> i) & 1) {
          if (!((st.col >> i) & 1)) cls += ' white'; // shown inverted: the level data's "black" is drawn white, so the goal reads "all white"
          if (closed) cls += ' lock';
          if (k >= 0) {
            const pad = el.lastChild;
            const button = lockButtons[k];
            const gr = closed ? LOCK.group(L, st.col, k) : null;
            const blocked = LOCK.blocked(L, st, k, gr);
            if (button) {
              button.textContent = (closed ? 'Open ' : 'Opened ') + lockLetter(k);
              button.disabled = won || !!blocked;
              button.title = closed ? blocked : '';
            }
            if (closed) {
              pad.className = 'padlock' + (blocked ? ' off' : '');
              pad.querySelector('.num').textContent = [lockLetter(k), ...LOCK.blocks.map((b) => (b.label ? b.label(L, st, k, gr) : '')).filter(Boolean)].join('  ');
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
      p.L = LOCK.parse(level); p.st = LOCK.start(p.L); p.hist = [];
      build({ enter: !!opts.enter, cell: opts.cell || 96 }); p.render(-1);
    };
    p.won = () => LOCK.won(p.L, p.st);
    const say = (t) => { if (on.say && !p.won()) on.say(t); };
    p.shake = (i) => { const el = p.cells[i]; el.classList.remove('shake'); void el.offsetWidth; el.classList.add('shake'); };
    p.move = function ([what, x]) {
      if (p.won()) return false;
      const L = p.L, i = what === 'open' ? L.lockAt[x] : x;
      const ns = what === 'open' ? LOCK.open(L, p.st, x) : LOCK.canFlip(L, p.st, x, LOCK.held(L, p.st)) ? LOCK.flip(L, p.st, x) : null;
      if (!ns) return false;
      p.hist.push([p.st, i]); p.st = ns; p.render(i); return true;
    };
    p.tap = function (i) {
      const L = p.L;
      if (p.won()) return;
      const why = LOCK.whyNot(L, p.st, i, LOCK.held(L, p.st));
      if (why) { if (why !== ' ') { say(why); p.shake(i); } return; }
      p.move(['flip', i]);
    };
    p.undo = () => { if (p.hist.length) { const h = p.hist.pop(); p.st = h[0]; p.render(h[1]); } };
    p.reset = () => { if (p.hist.length) { p.st = LOCK.start(p.L); p.hist = []; p.render(-2); } };
    board.addEventListener('click', (e) => { const c = e.target.closest('.cell'); if (c && on.tap) on.tap(+c.dataset.i, e); });
    return p;
  };
})();
