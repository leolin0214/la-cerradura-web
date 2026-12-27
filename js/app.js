// The game: menu, level switching and saved progress. Levels come from levels/index.json (place -> id) and
// levels/<id>.json; drawing and playing a level is js/view.js.
(function () {
  const $ = (id) => document.getElementById(id), store = window.localStorage, ico = LOCK.icon;
  let places = [], index = { chapters: {}, levels: {} };   // places: ['A01', ...] in play order
  let done = JSON.parse(store.getItem('lock.solved') || '{}');   // level id -> fewest moves it was solved in
  let perfect = JSON.parse(store.getItem('lock.perfect') || '{}');   // level id -> 1 once solved in the fewest moves possible
  let li = -1, shown = null, busy = 0;
  const cache = {};
  const level = (id) => (cache[id] = cache[id] || fetch('levels/' + id + '.json', { cache: 'no-cache' }).then((r) => { if (!r.ok) throw new Error('levels/' + id + '.json is missing'); return r.json(); }));
  const idOf = (k) => index.levels[places[k]];
  const title = (k) => places[k][0] + +places[k].slice(1);

  $('back').innerHTML = ico('<path d="M19 12H5M11 6l-6 6 6 6"/>');
  $('undo').innerHTML = ico('<path d="M9 14 4 9l5-5"/><path d="M4 9h10a6 6 0 0 1 0 12h-3"/>');
  $('reset').innerHTML = ico('<path d="M4 4v6h6"/><path d="M5.5 15a8 8 0 1 0 1-8.5L4 10"/>');
  $('help').innerHTML = ico('<path d="M9.2 9a3 3 0 1 1 4.3 2.7c-.9.5-1.5 1.2-1.5 2.3"/><path d="M12 18h.01"/>');
  $('prev').innerHTML = ico('<path d="m14 6-6 6 6 6z" fill="currentColor"/>');
  $('nextlv').innerHTML = ico('<path d="m10 6 6 6-6 6z" fill="currentColor"/>');


  const player = LOCK.player($('board'), {
    tap(i) { if (!busy) player.tap(i); },
    say(t) { $('status').className = 'show'; $('status').textContent = t; },
    changed(p) {
      $('undo').disabled = !p.hist.length; $('reset').disabled = !p.hist.length;
      $('count').textContent = 'Moves ' + p.hist.length + (p.L.sol ? ' · recorded ' : ' · best ') + p.L.best;
      const won = p.won(), id = idOf(li), optimal = !p.L.sol && p.hist.length <= p.L.best;
      if (won && !(done[id] <= p.hist.length)) { done[id] = p.hist.length; store.setItem('lock.solved', JSON.stringify(done)); }
      if (won && optimal && !perfect[id]) { perfect[id] = 1; store.setItem('lock.perfect', JSON.stringify(perfect)); }
      $('status').className = won ? 'show ok' : '';
      if (won) $('status').innerHTML = '<strong>' + (optimal ? 'Perfect.' : 'Solved.') + '</strong> ' + (places[li + 1] ? '<button id="next">Next level</button>' : 'That was the last level.');
    },
  });

  function show(v) { if (shown === v) return; shown = v; $('menu').hidden = v !== 'menu'; $('game').hidden = v !== 'game'; }
  function menu() { li = -1; nav(); show('menu'); if (location.hash) window.history.replaceState(null, '', location.pathname + location.search); }
  function nav() {
    const letters = [...new Set(places.map((p) => p[0]))];
    $('nav').innerHTML = letters.map((c) => '<div class="chap"><div class="cletter">' + c + '</div><div class="lv">' +
      places.map((p, k) => (p[0] === c ? '<button data-l="' + k + '" class="' + (perfect[idOf(k)] ? 'done perfect' : done[idOf(k)] ? 'done' : '') + '"' + (perfect[idOf(k)] ? ' title="Solved in the fewest moves"' : '') + '>' + +p.slice(1) + '</button>' : '')).join('') +
      '</div><div class="cname">' + (index.chapters[c] || '') + '</div></div>').join('');
  }
  async function open(k) {
    li = k;
    const first = !places[k - 1] || places[k - 1][0] !== places[k][0];
    if (location.hash !== '#' + places[k]) window.history.replaceState(null, '', '#' + places[k]);
    $('title').textContent = title(k);
    $('title').title = index.chapters[places[k][0]] || '';
    $('prev').disabled = k === 0; $('nextlv').disabled = !places[k + 1];
    clearTimeout(busy); busy = 0;
    const wait = shown === 'game' ? new Promise((ok) => { $('board').classList.add('out'); $('status').className = ''; busy = setTimeout(ok, 220); }) : (show('game'), Promise.resolve());
    let lv;
    try { [lv] = await Promise.all([level(idOf(k)), wait]); } catch (e) { busy = 0; $('status').className = 'show'; $('status').textContent = e.message; return; }
    if (li !== k) return;   // another level was asked for meanwhile
    busy = 0;
    const L = LOCK.parse(JSON.parse(JSON.stringify(lv)));
    $('rules').innerHTML = LOCK.rulesFor(L).map((t) => '<li>' + t + '</li>').join('');
    $('rulesBox').hidden = !first || !!done[idOf(k)];
    const fit = Math.floor(Math.min((innerWidth - 24) / L.cols, (innerHeight - 190) / L.rows, 110));
    player.load(L, { enter: true, cell: Math.max(fit, 36) });
    $('board').dataset.k = places[k]; $('board').classList.remove('out');
    if (places[k + 1]) level(idOf(k + 1)).catch(() => {});
  }
  $('nav').onclick = (e) => { const b = e.target.closest('button'); if (b) open(+b.dataset.l); };
  $('status').onclick = (e) => { if (e.target.id === 'next') open(li + 1); };
  $('back').onclick = menu;
  $('prev').onclick = () => open(li - 1);
  $('nextlv').onclick = () => open(li + 1);
  $('help').onclick = () => { $('rulesBox').hidden = !$('rulesBox').hidden; };
  $('undo').onclick = () => { if (!busy) player.undo(); };
  $('reset').onclick = () => { if (!busy) player.reset(); };
  window.addEventListener('keydown', (e) => {
    if (li < 0) return;
    if (e.key === 'z' || e.key === 'u') $('undo').click();
    else if (e.key === 'r') $('reset').click();
    else if (e.key === 'Escape' || e.key === 'q') menu();
    else if (e.key === 'ArrowLeft' && li > 0) open(li - 1);
    else if (e.key === 'ArrowRight' && places[li + 1]) open(li + 1);
  });
  function route() { const k = places.indexOf(location.hash.slice(1)); if (k >= 0) { if (k !== li) open(k); } else menu(); }
  fetch('levels/index.json', { cache: 'no-cache' }).then((r) => r.json()).then((ix) => {
    index = ix; places = Object.keys(ix.levels).sort();
    // progress saved by the older version was kept by position; carry it over once
    const old = JSON.parse(store.getItem('lock.done') || 'null');
    if (old && !store.getItem('lock.solved')) {
      for (const k in old) {
        if (!/^(0|[1-9][0-9]?)$/.test(k)) continue;
        const slot = String.fromCharCode(65 + Math.floor(k / 10)) + String(k % 10 + 1).padStart(2, '0');
        if (index.levels[slot]) done[index.levels[slot]] = old[k];
      }
      store.setItem('lock.solved', JSON.stringify(done));
    }
    window.addEventListener('hashchange', route);
    route();
  }).catch(() => { $('nav').innerHTML = '<p class="cname">The levels could not be loaded. Start the game with <b>node tools/server.js</b> and open http://localhost:8080/ (a page opened straight from a folder cannot read the level files).</p>'; });
})();
