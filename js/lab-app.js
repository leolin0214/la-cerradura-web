(() => {
  const L = RulesLab, $ = id => document.getElementById(id);
  const cards = {
    latch: 'Open a lock to flip its same-color group. Close it to hold its current group again without flipping anything. An open lock can still be used later.',
    shift: 'Each lock flips the same-color group at its current tile. When a linked lock opens, its partner moves to the dashed destination and holds the group there instead.',
    share: 'Two locks claim each striped shared tile, one in light and one in dark. A lock opens only when all its claims match. Opening flips its group and its claimed tiles once each.',
    cross: 'A hand flip turns its tile and all orthogonal neighbors. It only works if none of those tiles are held or pinned. Locks still turn just their own same-color group.',
  };
  const scores = ['difficulty', 'interestingness'];
  const coord = (b, i) => `row ${Math.floor(i / b.w) + 1}, column ${i % b.w + 1}`;
  let levels, b, history, started, frozen, notice = 0;
  const state = () => history.at(-1);
  const elapsed = () => frozen ?? performance.now() - started;
  const format = ms => `${Math.floor(ms / 60000)}:${String(Math.floor(ms / 1000) % 60).padStart(2, '0')}`;
  const drawTime = () => { if (b) $('timer').textContent = format(elapsed()); };
  function button(label, fn) {
    const el = document.createElement('button');
    el.type = 'button'; el.textContent = label; el.addEventListener('click', fn);
    return el;
  }
  function list(parent, items, chosen, getLabel, click) {
    $(parent).replaceChildren(...items.map(item => {
      const el = button(getLabel(item), () => click(item));
      if (item === chosen) el.setAttribute('aria-current', 'true');
      return el;
    }));
  }
  function render() {
    const s = state(), done = L.won(b, s), held = L.held(b, s);
    const legal = new Set(L.actions(b, s).map(({ type, i }) => type + i));
    const board = $('board');
    board.style.setProperty('--cols', b.w);
    const focus = document.activeElement.id;
    board.replaceChildren(...[...b.cells].map((c, i) => {
      if (c === '#') return document.createElement('span');
      const here = b.locks.map((l, k) => ({ l, k })).filter(({ l, k }) =>
        (b.rule === 'latch' || s.closed & L.bit(k)) && L.anchor(l, s) === i);
      const closed = here.find(({ k }) => s.closed & L.bit(k));
      const targets = b.locks.filter((l, k) => (s.closed & L.bit(k)) && l.shift?.to === i && L.anchor(l, s) !== i);
      const claims = b.locks.flatMap(l => (l.claims || []).filter(([j]) => j === i)
        .map(([, dark]) => l.id + (dark ? '●' : '○')));
      const label = [...here.map(({ l }) => l.id), ...targets.map(l => '→' + l.id), ...claims].join(' ');
      const type = closed && here.length === 1 ? 'lock' : 'flip', n = type === 'lock' ? closed.k : i;
      const el = button(label, () => play(type, n));
      el.id = 'tile-' + i; el.dataset.cell = i;
      const dark = Boolean(s.dark & L.bit(i)), pin = Boolean(b.pins & L.bit(i));
      el.className = ['cell', dark && 'dark', pin && 'pin', (held & L.bit(i)) && 'held',
        here.length && 'lock', targets.length && 'target', claims.length && 'claim'].filter(Boolean).join(' ');
      el.setAttribute('aria-label', [coord(b, i), dark ? 'dark' : 'light', pin && 'pinned', label,
        type === 'lock' ? 'open lock ' + closed.l.id : 'hand flip'].filter(Boolean).join(', '));
      el.disabled = done || !legal.has(type + n);
      return el;
    }));
    $('locks').replaceChildren(...b.locks.map((l, k) => {
      const closed = Boolean(s.closed & L.bit(k));
      const el = button(`${closed ? 'Open' : b.rule === 'latch' ? 'Close' : 'Opened'} ${l.id}`, () => play('lock', k));
      el.id = 'lock-' + k;
      el.disabled = done || !legal.has('lock' + k);
      return el;
    }));
    if (/^(tile|lock)-\d+$/.test(focus)) $(focus)?.focus();
    $('hints').textContent = b.rule === 'share' ? '○ needs light · ● needs dark' :
      b.rule === 'shift' ? b.locks.filter(l => l.shift).map(l => `Opening ${b.locks[l.shift.by].id} moves ${l.id} to ${coord(b, l.shift.to)}.`).join(' ') : '';
    const moves = history.length - 1;
    $('moves').textContent = `${moves} moves · Best ${b.best}`;
    $('status').textContent = done ? (moves === b.best ? 'Perfect!' : 'Solved!') : '';
    $('undo').disabled = !moves;
    $('report').disabled = false;
    drawTime();
  }
  function play(type, i) {
    if (L.won(b, state())) return;
    const next = L.move(b, state(), type, i);
    if (!next) return;
    history.push(next);
    if (L.won(b, next)) frozen = elapsed();
    render();
  }
  function reset() {
    history = [b.start]; started = performance.now(); frozen = null;
    render();
  }
  function load(level) {
    b = L.board(level);
    $('title').textContent = L.names[b.rule];
    $('rule').textContent = cards[b.rule];
    $('goal').textContent = 'Goal: make every tile light.';
    $('level-name').textContent = `${b.id} · ${b.name}`;
    list('variants', Object.keys(L.names), b.rule, rule => L.names[rule], rule => select(levels.find(l => l.rule === rule)));
    list('levels', levels.filter(l => l.rule === b.rule), level, l => l.id, select);
    notice++;
    $('report-note').textContent = '';
    for (const key of scores) {
      const input = $(key);
      let saved;
      try { saved = JSON.parse(localStorage.getItem('rulesLab.ratings'))?.[b.id]?.[key]; } catch {}
      input.value = saved ?? input.defaultValue;
      $(key + '-score').value = input.value;
    }
    reset();
  }
  function select(level) {
    if (location.hash !== '#' + level.id) location.hash = level.id;
  }
  $('undo').addEventListener('click', () => {
    if (history.length <= 1) return;
    history.pop();
    if (frozen !== null) { started = performance.now() - frozen; frozen = null; }
    render();
  });
  $('reset').addEventListener('click', reset);
  for (const key of scores) $(key).addEventListener('input', () => { $(key + '-score').value = $(key).value; });
  $('feedback').addEventListener('submit', async e => {
    e.preventDefault();
    if (!b) return;
    const current = ++notice, timeMs = Math.floor(elapsed()), id = 'lab-' + b.id.toLowerCase();
    const ratings = Object.fromEntries(scores.map(k => [k, $(k).valueAsNumber]));
    let note = 'Feedback could not be saved.';
    try {
      const saved = JSON.parse(localStorage.getItem('rulesLab.ratings')) || {};
      localStorage.setItem('rulesLab.ratings', JSON.stringify({ ...saved, [b.id]: ratings }));
      note = 'Saved on this device only.';
    } catch {}
    $('report-note').textContent = 'Sending…';
    try {
      const res = await fetch('/api/report', { method: 'POST', headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ id, level: b.id, ...ratings, timeMs, time: format(timeMs),
          moves: history.length - 1, best: b.best, solved: L.won(b, state()), at: new Date().toISOString() }) });
      if (res.ok && (await res.json()).ok) note = 'Feedback sent. Thanks!';
    } catch {}
    if (current === notice) $('report-note').textContent = note;
  });
  fetch('lab-levels.json').then(r => {
    if (!r.ok) throw new Error('Could not load levels.');
    return r.json();
  }).then(data => {
    levels = data;
    const fromHash = () => {
      const level = levels.find(l => '#' + l.id === location.hash) || levels[0];
      if (level.id !== b?.id) load(level);
    };
    window.addEventListener('hashchange', fromHash);
    fromHash();
    setInterval(drawTime, 200);
  }).catch(() => { $('status').textContent = 'Could not load levels.'; });
})();
