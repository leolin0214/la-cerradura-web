(() => {
  const L = globalThis.RulesLab;
  const cards = {
    latch: 'Double-tap a closed lock to turn its connected same-color group. Tap a released tile to flip it by hand. Use the Close buttons below the board to hold a lock’s current group again without turning anything.',
    shift: 'Double-tap a lock to turn its connected same-color group. Opening a linked lock moves its partner to the marked destination, where it holds a new group.',
    share: 'Double-tap a lock to turn its group and claimed tiles once each, but only when all its claims match. On a shared tile, ○ means the lock wants white and ● means it wants black.',
    cross: 'A tap turns its tile and all orthogonal neighbors, but only if none are held or pinned. Double-tap a lock to turn just its connected same-color group.',
    free: 'Locks don’t hold tiles. Tap any unpinned tile, even a lock’s own tile, to flip it. Use the Open buttons below the board to spend a lock and turn its connected same-color group.',
  };

  function parse(level) {
    const grid = level.grid.map(row => row.replace(/s/g, 'W').replace(/S/g, 'B'));
    return LOCK.parse({ grid, mark: grid.map(row => '.'.repeat(row.length)), best: level.best, lab: L.board(level) });
  }

  function rules(b) {
    const ideas = [L.names[b.rule] + ': ' + cards[b.rule], 'Make every tile white.'];
    for (const l of b.locks.filter(l => l.shift)) {
      ideas.push(`Opening ${b.locks[l.shift.by].id} moves ${l.id} to row ${Math.floor(l.shift.to / b.w) + 1}, column ${l.shift.to % b.w + 1}.`);
    }
    if (b.pins) ideas.push('Striped tiles are pinned: only a lock can flip them.');
    if (b.rule === 'free') ideas.push('Best counts all hand flips and lock openings.');
    return ideas;
  }

  const isClosed = (s, k) => Boolean(s.closed & L.bit(k));
  const present = (b, s, k) => isClosed(s, k) || b.rule === 'latch';
  const onTile = (b, s, i, k) => present(b, s, k) && L.anchor(b.locks[k], s) === i;
  const lockAt = (b, s, i) => b.rule === 'free' ? -1 : b.locks.findIndex((l, k) => isClosed(s, k) && L.anchor(l, s) === i);
  const tile = pad => '<span class="padlock">' + pad + '<span class="num"></span></span><span class="labMark"></span>';

  function decorate(b, s, i, held, el) {
    const pad = el.querySelector('.padlock'), mark = el.querySelector('.labMark');
    const here = b.locks.map((_, k) => k).filter(k => onTile(b, s, i, k));
    const targets = b.locks.filter((l, k) => isClosed(s, k) && l.shift?.to === i && L.anchor(l, s) !== i);
    const claims = b.locks.flatMap(l => (l.claims || []).filter(([j]) => j === i)
      .map(([, dark]) => l.id + (dark ? '●' : '○')));
    mark.textContent = [...targets.map(l => '→' + l.id), ...claims].join(' ');
    pad.className = 'padlock' + (!here.length ? ' gone' : here.some(k => !isClosed(s, k)) ? ' labUnlatched' :
      here.every(k => !L.move(b, s, 'lock', k, held)) ? ' off' : '');
    pad.querySelector('.num').textContent = here.map(k => b.locks[k].id).join(' ');
    if (!(b.active & L.bit(i))) return '';
    return (!(s.dark & L.bit(i)) ? ' white' : '') + (held & L.bit(i) ? ' locked' : '') + (here.length ? ' lock' : '');
  }

  function controls(el, player) {
    const b = player.L.lab;
    const latch = b.rule === 'latch';
    el.hidden = !latch && b.rule !== 'free';
    if (el.hidden) return;
    const focus = document.activeElement.dataset.labLock;
    el.replaceChildren(...b.locks.map((l, k) => {
      const button = document.createElement('button');
      button.type = 'button';
      button.dataset.labLock = k;
      const closed = isClosed(player.st, k);
      button.textContent = (latch ? 'Close ' : closed ? 'Open ' : 'Opened ') + l.id;
      button.disabled = (latch ? closed : !closed) || player.won();
      button.onclick = () => player.move(['open', k]);
      return button;
    }));
    if (focus !== undefined) el.children[focus]?.focus();
  }

  function flipHint(b, s, i) {
    if (L.move(b, s, 'flip', i)) return '';
    if (!(b.active & L.bit(i))) return ' ';
    if (b.pins & L.bit(i)) return 'This tile is pinned.';
    if (b.rule === 'cross') return 'A tile in this cross is held or pinned.';
    return 'A lock is holding this tile.';
  }

  LOCK.labView = { parse, rules, tile, decorate, controls, flipHint, lockAt,
    name: rule => L.names[rule], anchor: L.anchor, move: L.move, won: L.won, held: L.held };
})();
