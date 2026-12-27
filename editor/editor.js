// The level editor. Paint a board with the tools each block offers, see the solver's verdict as you go, let the
// generator propose boards, and save levels as levels/<id>.json with their place in levels/index.json.
// Not part of the published game: it is served only by `node tools/server.js --admin`, on this machine.
// Needs that server for reading and writing the files; the solver and generator run in editor/worker.js.
(function () {
  const $ = (id) => document.getElementById(id), store = window.localStorage, esc = (s) => String(s).replace(/[&<>"]/g, (c) => '&#' + c.charCodeAt(0) + ';');
  $('back').innerHTML = LOCK.icon('<path d="M19 12H5M11 6l-6 6 6 6"/>');

  let index = { chapters: {}, levels: {} }, levels = {};       // as on disk
  let cur = null;                                              // the board being edited: { id, rows, cols, cells: [{ g, m, e }] }
  let dirty = false, mode = 'edit', tool = null, last = null, results = {};
  const colored = (c) => LOCK.pairs.some((p) => p.includes(c.g));
  // the tools of the core rules; every block adds its own (the `tools` part of its file)
  const TOOLS = [
    { id: 'white', label: 'White', apply(c) { if (colored(c)) c.g = LOCK.pairs.find((p) => p.includes(c.g))[0]; } },   // data "black" is drawn white
    { id: 'black', label: 'Black', apply(c) { if (colored(c)) c.g = LOCK.pairs.find((p) => p.includes(c.g))[1]; } },
    { id: 'free', label: 'Free cell', apply(c) { c.g = colored(c) ? LOCK.recast(c.g, ['b', 'w']) : 'b'; } },
    { id: 'lock', label: 'Lock', apply(c) { if (colored(c)) { if (c.m === '.') c.e = '.'; c.m = 'L'; } } },
    ...LOCK.blocks.flatMap((b) => b.tools || []),
    { id: 'erase', label: 'Remove lock or mark', apply(c) { c.m = '.'; c.e = '.'; } },
  ];
  const slotOf = (id) => Object.keys(index.levels).find((s) => index.levels[s] === id) || '';
  const toLevel = (b) => { const row = (f) => Array.from({ length: b.rows }, (_, r) => b.cells.slice(r * b.cols, (r + 1) * b.cols).map(f).join('')); return LOCK.plain({ grid: row((c) => c.g), mark: row((c) => c.m), extra: row((c) => c.e), sol: b.sol }); };
  const fromLevel = (id, lv) => ({ id, sol: lv.sol, rows: lv.grid.length, cols: lv.grid[0].length,
    cells: lv.grid.join('').split('').map((g, i) => ({ g, m: lv.mark.join('')[i], e: lv.extra ? lv.extra.join('')[i] : '.' })) });
  const blank = () => fromLevel(null, { grid: ['bbbb', 'bbbb', 'bbbb', 'bbbb'], mark: ['....', '....', '....', '....'] });
  const note = (t, bad) => { $('note').textContent = t; $('note').className = bad ? 'bad' : ''; clearTimeout(note.t); note.t = setTimeout(() => { $('note').textContent = ''; }, 6000); };
  const api = (method, url, data) => fetch(url, { method, headers: { 'Content-Type': 'application/json' }, body: data ? JSON.stringify(data) : undefined })
    .then((r) => r.json().then((j) => { if (!r.ok) throw new Error(j.error || r.statusText); return j; }));

  // ---- board ----
  let playback = null;
  function stopPlayback() { clearInterval(playback); playback = null; }
  const player = LOCK.player($('board'), {
    tap(i) {
      if (mode === 'play') { if (playback === null) player.tap(i); return; }
      if (!tool) return;
      const cell = cur.cells[i], { g, m, e } = cell;
      tool.apply(cell, +$('arg').value);
      if (cell.g !== g || cell.m !== m || cell.e !== e) changed();
    },
    say(t) { $('status').className = 'show'; $('status').textContent = t; },
    changed(p) {
      if (mode !== 'play') return;
      $('status').className = p.won() ? 'show ok' : '';
      if (!p.won()) return;
      $('status').textContent = 'Solved in ' + p.hist.length + ' moves.';
      if (playback !== null || !p.hist.length || (cur.sol && cur.sol.length <= p.hist.length)) return;
      cur.sol = p.hist.map((h) => h[2]); dirty = true;
      $('status').textContent += ' Solution recorded.';
      verify(); head(true);
    },
  });
  function draw() {
    stopPlayback();
    const lv = toLevel(cur), size = Math.max(40, Math.min(84, Math.floor(Math.min(560 / cur.cols, (innerHeight - 330) / cur.rows))));
    $('nr').textContent = cur.rows; $('nc').textContent = cur.cols; $('status').className = '';
    try { player.load(lv, { cell: size }); } catch (e) { $('board').innerHTML = ''; }
  }
  function changed() { delete cur.sol; dirty = true; draw(); verify(); head(); }
  function head(keepId) {
    if (!cur) return;
    if (!keepId) $('lid').value = cur.id || '';
    $('lid').placeholder = 'new';
    document.title = (dirty ? '* ' : '') + 'La Cerradura – level editor';
    $('del').disabled = !cur.id || !levels[cur.id];
    for (const el of $('list').querySelectorAll('.it')) el.classList.toggle('on', el.dataset.id === cur.id);
  }
  function load(b, keepPlace) {
    cur = b; dirty = false; setMode('edit'); draw(); verify();
    if (!keepPlace) { $('place').value = b.id ? slotOf(b.id) : ''; chapterBox(); }
    head();
  }
  function chapterBox() { const c = $('place').value.trim().toUpperCase()[0]; $('chapter').value = (c && index.chapters[c]) || ''; $('chapter').disabled = !c; }
  $('place').oninput = chapterBox;
  function setMode(m) {
    mode = m;
    for (const b of $('mode').children) b.classList.toggle('on', b.dataset.m === m);
    document.querySelector('.sizes').hidden = m !== 'edit'; document.querySelector('.playtools').hidden = m !== 'play';
    $('palette').style.visibility = m === 'edit' ? '' : 'hidden'; $('argRow').hidden = m !== 'edit' || !(tool && tool.arg);
  }
  $('mode').onclick = (e) => { const m = e.target.dataset.m; if (m) { setMode(m); draw(); } };
  $('undo').onclick = () => { stopPlayback(); player.undo(); };
  $('reset').onclick = () => { stopPlayback(); player.reset(); };
  $('solve').onclick = () => {
    if (!last || !last.a) return note('There is no solution to play.', true);
    const moves = last.a.sol;
    draw();
    let i = 0;
    playback = setInterval(() => { if (!player.move(moves[i++]) || i === moves.length) stopPlayback(); }, 500);
  };
  document.querySelector('.sizes').onclick = (e) => {
    const s = e.target.dataset.s; if (!s) return;
    const fresh = () => ({ g: 'b', m: '.', e: '.' });
    let { rows, cols, cells } = cur;
    if (s === 'r+') { if ((rows + 1) * cols > LOCK.MAX_CELLS) return note('A board can have at most ' + LOCK.MAX_CELLS + ' cells.', true); for (let c = 0; c < cols; c++) cells.push(fresh()); rows++; }
    if (s === 'r-' && rows > 1) { cells.length -= cols; rows--; }
    if (s === 'c+') { if (rows * (cols + 1) > LOCK.MAX_CELLS) return note('A board can have at most ' + LOCK.MAX_CELLS + ' cells.', true); for (let r = rows; r > 0; r--) cells.splice(r * cols, 0, fresh()); cols++; }
    if (s === 'c-' && cols > 1) { for (let r = rows; r > 0; r--) cells.splice(r * cols - 1, 1); cols--; }
    if (cur.rows !== rows || cur.cols !== cols) { cur.rows = rows; cur.cols = cols; changed(); }
  };

  // ---- tools: each button shows what the tool does to one sample cell ----
  function palette() {
    $('palette').innerHTML = TOOLS.map((t) => '<button data-t="' + t.id + '" title="' + esc(t.label) + '"><div class="mini board"></div>' + esc(t.label) + '</button>').join('');
    TOOLS.forEach((t, k) => {
      const c = { g: t.id === 'black' ? 'b' : t.id === 'white' ? 'w' : 'b', m: '.', e: '.' };
      if (t.id === 'erase') { c.g = 'w'; } else t.apply(c, t.arg ? t.arg.value : 0);
      const p = LOCK.player($('palette').children[k].firstChild, {});
      p.load(LOCK.plain({ grid: [c.g], mark: [c.m], extra: [c.e] }), { cell: 40 });
    });
    pick('white');
  }
  function pick(id) {
    tool = TOOLS.find((t) => t.id === id);
    for (const b of $('palette').children) b.classList.toggle('on', b.dataset.t === id);
    $('argRow').hidden = !tool.arg;
    if (tool.arg) { $('argLabel').textContent = tool.arg.label; $('arg').min = tool.arg.min; $('arg').max = tool.arg.max; $('arg').value = tool.arg.value; }
  }
  $('palette').onclick = (e) => { const b = e.target.closest('button'); if (b) pick(b.dataset.t); };

  // ---- solver ----
  const solver = new Worker('worker.js'); let asked = 0; const waiting = {};
  const ask = (lv, matters) => new Promise((ok) => { waiting[++asked] = ok; solver.postMessage({ job: 'verify', n: asked, lv, matters }); });
  solver.onmessage = (e) => { const ok = waiting[e.data.n]; delete waiting[e.data.n]; if (ok) ok(e.data); };
  let latest = 0;
  function solutionControls() {
    $('save').disabled = $('saveNew').disabled = !last || !!last.problems.length;
    $('solve').disabled = !last || !last.a;
  }
  function verify() {
    const mine = ++latest; last = null; $('verdict').textContent = 'Solving…';
    solutionControls();
    ask(toLevel(cur), true).then((v) => { if (mine !== latest) return; last = v; verdict(v); solutionControls(); });
  }
  const pct = (a, b) => (100 * a / b).toFixed(0) + '%';
  const moveCount = (n) => n + (n === 1 ? ' move' : ' moves');
  function verdict(v) {
    if (v.problems.length) {
      $('verdict').innerHTML = '<b class="bad">Not usable yet</b><ul>' + v.problems.map((p) => '<li>' + esc(p) + '</li>').join('') + '</ul>' +
        (v.capped ? '<p>Switch to Play and solve the board to record a solution and enable saving.</p>' : '');
      return;
    }
    if (v.capped) {
      $('verdict').innerHTML = '<b class="good">Solution recorded: ' + moveCount(v.a.moves) + '</b><p>The solver reached its search limit. The recorded solution is valid; the fewest moves are unknown.</p>';
      return;
    }
    const a = v.a, L = LOCK.parse(toLevel(cur)), opens = new Set(a.sol.filter((m) => m[0] === 'open').map((m) => m[1]));
    const notes = [];
    if (opens.size < L.lockAt.length) notes.push('The shortest solution leaves ' + (L.lockAt.length - opens.size) + ' lock(s) closed.');
    for (const m of v.matters || []) if (!m.ok) notes.push(m.name + ': the level can be solved without it.');
    $('verdict').innerHTML = '<b class="good">Solvable</b><table>' +
      '<tr><td>Fewest moves</td><td>' + a.moves + '</td></tr><tr><td>Positions</td><td>' + a.total + '</td></tr>' +
      '<tr><td>Still solvable</td><td>' + pct(a.alive, a.total) + '</td></tr><tr><td>Losing moves</td><td>' + pct(a.traps, a.edges) + '</td></tr>' +
      '<tr><td>Score</td><td>' + v.score.toFixed(1) + '</td></tr></table>' +
      (cur.sol ? '<p class="hint">Solution recorded: ' + moveCount(cur.sol.length) + '. The solver found a shortest solution.</p>' : '') +
      (notes.length ? '<ul>' + notes.map((n) => '<li>' + esc(n) + '</li>').join('') + '</ul>' : '') +
      '<p class="hint">Solution: ' + v.cells.map(([what, i]) => (what === 'open' ? 'open ' : 'flip ') + 'r' + (((i / cur.cols) | 0) + 1) + 'c' + (i % cur.cols + 1)).join(', ') + '</p>';
  }

  // ---- list of levels ----
  function list() {
    const places = Object.keys(index.levels).sort(), placed = new Set(Object.values(index.levels));
    const item = (id, name) => { const r = results[id]; return '<div class="it" data-id="' + id + '"><span>' + name + '</span><code>' + id + '</code>' +
      '<span class="res ' + (r ? (r.ok ? 'good' : 'bad') : '') + '" title="' + esc(r ? r.text : '') + '">' + (r ? (r.ok ? '✓' : '✗') : levels[id].best + ' moves') + '</span></div>'; };
    let h = '';
    for (const c of [...new Set(places.map((p) => p[0]))]) h += '<h4>' + c + ' · ' + esc(index.chapters[c] || '') + '</h4>' + places.filter((p) => p[0] === c).map((p) => item(index.levels[p], p)).join('');
    const spare = Object.keys(levels).filter((id) => !placed.has(id)).sort();
    if (spare.length) h += '<h4>Spare (not in the game)</h4>' + spare.map((id) => item(id, '—')).join('');
    $('list').innerHTML = h; head();
  }
  const sure = () => !dirty || confirm('Discard the changes to this level?');
  $('list').onclick = (e) => { const it = e.target.closest('.it'); if (it && sure()) load(fromLevel(it.dataset.id, levels[it.dataset.id])); };
  $('new').onclick = () => { if (sure()) load(blank()); };
  $('verifyAll').onclick = async () => {
    $('verifyAll').disabled = true; results = {}; let bad = 0; const ids = Object.keys(levels);
    for (let k = 0; k < ids.length; k++) {
      const id = ids[k], v = await ask(levels[id], false);
      const text = v.problems.length ? v.problems.join(' ') : v.a.moves !== levels[id].best ? '"best" says ' + levels[id].best + ', but the ' + (v.capped ? 'recorded solution takes ' : 'fewest moves are ') + v.a.moves : '';
      results[id] = { ok: !text, text: text || 'Solvable in ' + v.a.moves + ' moves' }; if (text) bad++;
      note('Verifying ' + (k + 1) + ' / ' + ids.length);
      if (k % 10 === 9) list();
    }
    list(); $('verifyAll').disabled = false; note(bad ? bad + ' of ' + ids.length + ' levels have problems (marked ✗)' : 'All ' + ids.length + ' levels are solvable', bad > 0);
  };

  // ---- saving ----
  const newId = () => { for (;;) { const id = Math.floor(Math.random() * 36 ** 6).toString(36).padStart(6, '0'); if (!levels[id]) return id; } };
  async function save(asNew) {
    const revision = latest;
    const id = asNew ? newId() : ($('lid').value.trim() || newId()), place = $('place').value.trim().toUpperCase();
    if (place && !/^[A-Z][0-9]{2}$/.test(place)) return note('A place is a letter and two digits, like A01.', true);
    try {
      const r = await api('PUT', 'api/levels/' + encodeURIComponent(id), toLevel(cur));
      levels[id] = r.level;
      const ix = { chapters: { ...index.chapters }, levels: { ...index.levels } };
      for (const s in ix.levels) if (ix.levels[s] === id) delete ix.levels[s];
      const moved = place && ix.levels[place] && ix.levels[place] !== id ? ix.levels[place] : '';
      if (place) { ix.levels[place] = id; if ($('chapter').value.trim()) ix.chapters[place[0]] = $('chapter').value.trim(); }
      index = (await api('PUT', 'api/index', ix)).index;
      if (revision === latest) {
        cur.id = id; cur.sol = r.level.sol; dirty = false; verdict(last);
      }
      delete results[id]; list();
      note('Saved levels/' + id + '.json' + (place ? ' as ' + place : ' as a spare') + (moved ? '; ' + moved + ' is now a spare' : ''));
    } catch (e) { note(e.message, true); }
  }
  $('save').onclick = () => save(false); $('saveNew').onclick = () => save(true);
  $('del').onclick = async () => {
    if (!cur.id || !confirm('Delete levels/' + cur.id + '.json?')) return;
    try { index = (await api('DELETE', 'api/levels/' + cur.id)).index; delete levels[cur.id]; note('Deleted ' + cur.id); load(blank()); list(); } catch (e) { note(e.message, true); }
  };

  // ---- generator ----
  const genBlocks = LOCK.blocks.filter((b) => b.gen);
  const num = (id, v, max) => '<input type="number" id="' + id + '" value="' + v + '" min="0" max="' + max + '">';
  function recipeForm(S) {
    $('recipeForm').innerHTML = '<label>Rows ' + num('g-r', S.r, 6) + '</label><label>Columns ' + num('g-c', S.c, 6) + '</label>' +
      '<label>Locks ' + num('g-l0', S.locks[0], 5) + ' to ' + num('g-l1', S.locks[1], 5) + '</label><label>Free cells ' + num('g-f0', S.free[0], 30) + ' to ' + num('g-f1', S.free[1], 30) + '</label>' +
      '<label>Fewest moves at least ' + num('g-len', S.len || 0, 30) + '</label><label><input type="checkbox" id="g-easy"' + (S.easy ? ' checked' : '') + '> may be forgiving</label>' +
      genBlocks.map((b) => { const a = (S.blocks || {})[b.id] || 0;
        return '<div class="blk"><span>' + b.name + '</span>' + (b.gen.amount === 'range' ? num('g-' + b.id + '0', a ? a[0] : 0, 9) + ' to ' + num('g-' + b.id + '1', a ? a[1] : 0, 9) : num('g-' + b.id, a, 5)) + '</div>'; }).join('');
  }
  function readRecipe() {
    const v = (id) => Math.max(0, +$(id).value || 0), pair = (a, b) => [Math.min(v(a), v(b)), Math.max(v(a), v(b))];
    const S = { r: Math.max(1, v('g-r')), c: Math.max(1, v('g-c')), locks: pair('g-l0', 'g-l1'), free: pair('g-f0', 'g-f1'), len: v('g-len'), blocks: {} };
    if ($('g-easy').checked) S.easy = 1;
    for (const b of genBlocks) { const a = b.gen.amount === 'range' ? pair('g-' + b.id + '0', 'g-' + b.id + '1') : v('g-' + b.id); if (Array.isArray(a) ? a[1] : a) S.blocks[b.id] = a; }
    return S;
  }
  $('recipe').innerHTML = [...LOCK.RECIPE_CHAPTERS].flatMap((c) => Array.from({ length: 10 }, (_, j) => {
    const p = c + String(j + 1).padStart(2, '0'); return '<option>' + p + '</option>';
  })).join('');
  $('recipe').onchange = () => { const p = $('recipe').value; recipeForm(LOCK.recipe(p.charCodeAt(0) - 65, +p.slice(1) - 1)); };
  let searcher = null, seed = Date.now() % 100000;
  function stopSearch() { if (searcher) searcher.terminate(); searcher = null; $('gen').disabled = false; $('stop').disabled = true; }
  $('stop').onclick = () => { stopSearch(); $('genNote').textContent = 'Stopped.'; };
  $('gen').onclick = () => {
    const S = readRecipe();
    if (S.r * S.c > LOCK.MAX_CELLS) return note('A board can have at most ' + LOCK.MAX_CELLS + ' cells.', true);
    if (!sure()) return;
    $('gen').disabled = true; $('stop').disabled = false; $('genNote').textContent = 'Searching…';
    searcher = new Worker('worker.js');
    searcher.onmessage = (e) => {
      if (e.data.progress) { const p = e.data.progress; $('genNote').textContent = 'Tried ' + p.tried + ' boards, ' + p.valid + ' usable' + (p.score ? ', best score ' + p.score.toFixed(1) : '') + '…'; return; }
      const f = e.data.found; stopSearch();
      if (!f) { $('genNote').textContent = 'No board met the recipe in that time. Try more seconds, more free cells or fewer kinds of block.'; return; }
      $('genNote').textContent = 'Tried ' + f.tried + ' boards, ' + f.valid + ' usable. Loaded the best one (score ' + f.score.toFixed(1) + ')' + (f.soft ? '.' : ', though it is shorter or more forgiving than asked.') + ' It is not saved yet.';
      const place = $('place').value; load(fromLevel(null, f.lv), true); $('place').value = place; dirty = true; head();
    };
    searcher.postMessage({ job: 'search', recipe: S, seconds: Math.max(1, +$('seconds').value || 10), seed: seed++ });
  };

  window.addEventListener('beforeunload', (e) => { if (dirty) e.preventDefault(); });
  palette(); recipeForm(LOCK.recipe(0, 0));
  api('GET', 'api/levels').then((d) => {
    index = d.index; levels = d.levels; list();
    const want = location.hash.slice(1), id = levels[want] ? want : index.levels[want] || index.levels[Object.keys(index.levels).sort()[0]];
    load(id ? fromLevel(id, levels[id]) : blank());
  }).catch((err) => { console.error(err); $('verdict').textContent = ''; $('list').innerHTML = '<p class="hint">The editor reads and writes the level files through its own small server. Start it with <b>node tools/server.js --admin</b> and open http://localhost:8080/editor/</p>'; load(blank()); });
})();
