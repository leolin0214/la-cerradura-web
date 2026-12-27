// The game: menu, level switching and saved progress. Levels come from levels/index.json (place -> id) and
// levels/<id>.json; drawing and playing a level is js/view.js.
(function () {
  const $ = (id) => document.getElementById(id), store = window.localStorage, ico = LOCK.icon;
  let places = [], index = { chapters: {}, levels: {} };   // places: ['A01', ...] in play order
  let done = JSON.parse(store.getItem('lock.solved') || '{}');   // level id -> fewest moves it was solved in
  let perfect = JSON.parse(store.getItem('lock.perfect') || '{}');   // level id -> 1 once solved in the fewest moves possible
  let feedback = readFeedback();
  let li = -1, shown = null, ready = false, opening = 0;
  let elapsed = 0, startedAt = null, tick, notice = 0, clearNote;
  const scores = ['difficulty', 'interestingness'];
  const cache = {};
  const lab = document.body.hasAttribute('data-lab');
  const level = (id) => (cache[id] = cache[id] || fetch('levels/' + id + '.json', { cache: 'no-cache' }).then((r) => { if (!r.ok) throw new Error('levels/' + id + '.json is missing'); return r.json(); }));
  const idOf = (k) => index.levels[places[k]];
  const title = (k) => places[k][0] + +places[k].slice(1);

  $('back').innerHTML = ico('<path d="M19 12H5M11 6l-6 6 6 6"/>');
  $('undo').innerHTML = ico('<path d="M9 14 4 9l5-5"/><path d="M4 9h10a6 6 0 0 1 0 12h-3"/>');
  $('reset').innerHTML = ico('<path d="M4 4v6h6"/><path d="M5.5 15a8 8 0 1 0 1-8.5L4 10"/>');
  $('help').innerHTML = ico('<path d="M9.2 9a3 3 0 1 1 4.3 2.7c-.9.5-1.5 1.2-1.5 2.3"/><path d="M12 18h.01"/>');
  $('prev').innerHTML = ico('<path d="m14 6-6 6 6 6z" fill="currentColor"/>');
  $('nextlv').innerHTML = ico('<path d="m10 6 6 6-6 6z" fill="currentColor"/>');
  const elapsedNow = () => elapsed + (startedAt === null ? 0 : performance.now() - startedAt);
  function formatTime(ms) {
    const s = Math.floor(ms / 1000);
    return Math.floor(s / 60) + ':' + String(s % 60).padStart(2, '0');
  }
  function drawTime() { $('timer').textContent = formatTime(elapsedNow()); }
  function startTime() {
    if (startedAt !== null) return;
    startedAt = performance.now();
    tick = setInterval(drawTime, 200);
  }
  function stopTime() {
    elapsed = elapsedNow(); startedAt = null;
    clearInterval(tick);
    drawTime();
  }
  function readFeedback() {
    try {
      const saved = JSON.parse(store.getItem('lock.feedback'));
      if (saved && typeof saved === 'object' && !Array.isArray(saved)) return saved;
    } catch {}
    return {};
  }
  function showScores() {
    const saved = ready ? feedback[idOf(li)] : null;
    for (const key of scores) {
      const input = $(key), value = saved?.[key];
      input.value = Number.isInteger(value) && value >= +input.min && value <= +input.max ? value : input.defaultValue;
      $(key + 'Score').value = input.value;
      input.disabled = !ready;
    }
    $('report').disabled = !ready;
  }
  function clearFeedbackNote() {
    clearTimeout(clearNote);
    $('feedbackNote').textContent = '';
    return ++notice;
  }
  async function sendReport(e) {
    e.preventDefault();
    if (!ready) return;
    const current = clearFeedbackNote(), id = idOf(li), timeMs = Math.floor(elapsedNow());
    const ratings = { difficulty: $('difficulty').valueAsNumber, interestingness: $('interestingness').valueAsNumber };
    const report = { level: places[li], id, ...ratings, timeMs, time: formatTime(timeMs),
      moves: player.hist.length, best: player.L.best, solved: player.won(), at: new Date().toISOString() };
    feedback = { ...readFeedback(), [id]: ratings };
    let message = 'Saved on this device only.';
    try { store.setItem('lock.feedback', JSON.stringify(feedback)); } catch { message = 'Feedback could not be saved.'; }
    try {
      const res = await fetch('/api/report', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(report), keepalive: true });
      if (res.ok && (await res.json()).ok === true) message = 'Feedback sent. Thanks!';
    } catch {}
    if (current !== notice) return;
    $('feedbackNote').textContent = message;
    clearNote = setTimeout(clearFeedbackNote, 2500);
  }

  const player = LOCK.player($('board'), {
    tap(i) { if (ready) player.tap(i); },
    say(t) { $('status').className = 'show'; $('status').textContent = t; },
    changed(p) {
      $('undo').disabled = !p.hist.length;
      $('count').textContent = 'Moves ' + p.hist.length + ' · best ' + p.L.best;
      if (lab) LOCK.labView.controls($('labLocks'), p);
      const won = p.won(), id = idOf(li);
      if (won) stopTime();
      else if (ready) startTime();
      if (won && !(done[id] <= p.hist.length)) { done[id] = p.hist.length; store.setItem('lock.solved', JSON.stringify(done)); }
      if (won && p.hist.length <= p.L.best && !perfect[id]) { perfect[id] = 1; store.setItem('lock.perfect', JSON.stringify(perfect)); }
      $('status').className = won ? 'show ok' : '';
      if (won) $('status').innerHTML = '<strong>' + (p.hist.length <= p.L.best ? 'Perfect.' : 'Solved.') + '</strong> ' + (places[li + 1] ? '<button id="next">Next level</button>' : 'That was the last level.');
    },
  });

  function show(v) { if (shown === v) return; shown = v; $('menu').hidden = v !== 'menu'; $('game').hidden = v !== 'game'; }
  function leaveLevel() {
    ++opening;
    ready = false;
    stopTime();
    showScores();
    clearFeedbackNote();
    $('undo').disabled = $('reset').disabled = true;
    $('labLocks').hidden = true;
  }
  function menu() { leaveLevel(); li = -1; nav(); show('menu'); if (location.hash) window.history.replaceState(null, '', location.pathname + location.search); }
  function nav() {
    const letters = [...new Set(places.map((p) => p[0]))];
    $('nav').innerHTML = letters.map((c) => '<div class="chap"><div class="cletter">' + c + '</div><div class="lv">' +
      places.map((p, k) => (p[0] === c ? '<button data-l="' + k + '" class="' + (perfect[idOf(k)] ? 'done perfect' : done[idOf(k)] ? 'done' : '') + '"' + (perfect[idOf(k)] ? ' title="Solved in the fewest moves"' : '') + '>' + +p.slice(1) + '</button>' : '')).join('') +
      '</div><div class="cname">' + (index.chapters[c] || '') + '</div></div>').join('');
  }
  async function open(k) {
    leaveLevel();
    const current = opening;
    elapsed = 0; drawTime();
    li = k;
    const first = !places[k - 1] || places[k - 1][0] !== places[k][0];
    if (location.hash !== '#' + places[k]) window.history.replaceState(null, '', '#' + places[k]);
    $('title').textContent = title(k);
    $('title').title = index.chapters[places[k][0]] || '';
    $('prev').disabled = k === 0; $('nextlv').disabled = !places[k + 1];
    $('board').classList.add('out');
    $('status').className = '';
    $('count').textContent = '';
    const wait = shown === 'game' ? new Promise((ok) => setTimeout(ok, 220)) : Promise.resolve();
    show('game');
    let lv;
    try { [lv] = await Promise.all([level(idOf(k)), wait]); } catch (e) {
      if (current === opening) { $('status').className = 'show'; $('status').textContent = e.message; }
      return;
    }
    if (current !== opening) return;
    const L = lab ? LOCK.labView.parse(lv) : LOCK.parse(JSON.parse(JSON.stringify(lv)));
    const rules = lab ? LOCK.labView.rules(L.lab) : LOCK.rulesFor(L);
    $('rules').replaceChildren(...rules.map(t => {
      const item = document.createElement('li');
      item.textContent = t;
      return item;
    }));
    $('rulesBox').hidden = !lab && (!first || !!done[idOf(k)]);
    if (lab) $('title').title += ' · ' + lv.name;
    const fit = Math.floor(Math.min((innerWidth - 24) / L.cols, (innerHeight - 268) / L.rows, 110));
    player.load(L, { enter: true, cell: Math.max(fit, 36) });
    $('board').dataset.k = places[k]; $('board').classList.remove('out');
    ready = true;
    $('reset').disabled = false;
    showScores();
    if (!player.won()) startTime();
    if (places[k + 1]) level(idOf(k + 1)).catch(() => {});
  }
  $('nav').onclick = (e) => { const b = e.target.closest('button'); if (b) open(+b.dataset.l); };
  $('status').onclick = (e) => { if (e.target.id === 'next') open(li + 1); };
  $('back').onclick = menu;
  $('prev').onclick = () => open(li - 1);
  $('nextlv').onclick = () => open(li + 1);
  $('help').onclick = () => { $('rulesBox').hidden = !$('rulesBox').hidden; };
  $('undo').onclick = () => { if (ready) player.undo(); };
  $('reset').onclick = () => {
    if (!ready) return;
    stopTime();
    elapsed = 0; drawTime();
    player.reset();
    if (!player.won()) startTime();
  };
  for (const key of scores) $(key).oninput = () => { $(key + 'Score').value = $(key).value; clearFeedbackNote(); };
  $('feedback').onsubmit = sendReport;
  window.addEventListener('keydown', (e) => {
    if (li < 0) return;
    if (scores.includes(e.target.id) && ['ArrowLeft', 'ArrowRight'].includes(e.key)) return;
    if (e.key === 'z' || e.key === 'u') $('undo').click();
    else if (e.key === 'r') $('reset').click();
    else if (e.key === 'Escape' || e.key === 'q') menu();
    else if (e.key === 'ArrowLeft' && li > 0) open(li - 1);
    else if (e.key === 'ArrowRight' && places[li + 1]) open(li + 1);
  });
  function route() { const k = places.indexOf(location.hash.slice(1)); if (k >= 0) { if (k !== li) open(k); } else menu(); }
  const get = async (url) => {
    const r = await fetch(url, { cache: 'no-cache' });
    if (!r.ok) throw new Error(url + ' is missing');
    return r.json();
  };
  const labIndex = async () => {
    await import('./lab-engine.js');
    await import('./lab-view.js');
    const chapters = {}, levels = {};
    for (const lv of await get('lab-levels.json')) {
      const id = 'lab-' + lv.id.toLowerCase();
      chapters[lv.id[0]] = LOCK.labView.name(lv.rule);
      levels[lv.id] = id;
      cache[id] = Promise.resolve(lv);
    }
    document.querySelector('.brand').textContent += ' · Rules Lab';
    return { chapters, levels };
  };
  (lab ? labIndex() : get('levels/index.json')).then((ix) => {
    index = ix; places = Object.keys(ix.levels);
    if (!lab) places.sort();
    // progress saved by the older version was kept by position; carry it over once
    const old = JSON.parse(store.getItem('lock.done') || 'null');
    if (!lab && old && !store.getItem('lock.solved')) { for (const k in old) if (places[k]) done[idOf(k)] = old[k]; store.setItem('lock.solved', JSON.stringify(done)); }
    window.addEventListener('hashchange', route);
    route();
  }).catch(() => { $('nav').innerHTML = '<p class="cname">The levels could not be loaded. Start the game with <b>node tools/server.js</b> and open http://localhost:8080/ (a page opened straight from a folder cannot read the level files).</p>'; });
})();
