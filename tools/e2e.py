# python3 tools/e2e.py  — starts tools/server.js --admin, plays every level in headless Chromium with the solver's answers,
# then uses the editor: paint, solve, generate, save, delete (needs playwright). Leaves the level files as they were.
import json, subprocess, pathlib, time
from playwright.sync_api import sync_playwright
root = pathlib.Path(__file__).resolve().parent.parent
sols = json.loads(subprocess.check_output(['node', 'tools/verify.js', '--json'], cwd=root))
server = subprocess.Popen(['node', 'tools/server.js', '--admin', '8791'], cwd=root, stdout=subprocess.DEVNULL); time.sleep(1)
base = 'http://localhost:8791/'
try:
  with sync_playwright() as p:
    b = p.chromium.launch(); page = b.new_page(viewport={'width': 1300, 'height': 900}); errs = []; fails = []
    page.on('pageerror', lambda e: errs.append(str(e)))
    page.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None)
    page.on('dialog', lambda d: d.accept())
    page.goto(base); page.wait_for_selector('#nav button')
    assert page.locator('#nav button.done').count() == 0, 'no saved progress'
    legacy = b.new_page()
    legacy.add_init_script("localStorage.setItem('lock.done', JSON.stringify({9: 7, 10: 4, 99: 15, 100: 1}));")
    legacy.goto(base); legacy.wait_for_selector('#nav button')
    original = {s['slot']: s['id'] for s in sols}
    assert legacy.evaluate("JSON.parse(localStorage.getItem('lock.solved'))") == {
        original['A10']: 7, original['B01']: 4, original['J10']: 15,
    }, 'legacy progress maps to the original 100 slots only'
    legacy.close()
    def play(s):
        for what, cell in s['moves']:
            if what == 'open': page.dblclick(f'#board .cell[data-i="{cell}"]')
            else: page.click(f'#board .cell[data-i="{cell}"]')
    for s in sols:
        page.evaluate(f"location.hash='#{s['slot']}'"); page.wait_for_selector(f'#board[data-k="{s["slot"]}"]:not(.out)')
        play(s)
        expected = 'Solved.' if s.get('recorded') else 'Perfect.'
        if expected not in page.inner_text('#status'): fails.append(s['slot'])
    # undo on the second level, and a single tap must not open a lock
    snap = lambda: page.evaluate("[...document.querySelectorAll('#board .cell, #board .padlock')].map(e => e.className.replace(' pop', '').replace(' shake', '')).join('|')")
    page.evaluate("location.hash='#A02'"); page.wait_for_selector('#board[data-k="A02"]:not(.out)'); before = snap()
    what, cell = sols[1]['moves'][0]
    page.dblclick(f'.cell[data-i="{cell}"]') if what == 'open' else page.click(f'.cell[data-i="{cell}"]')
    assert snap() != before, 'move'
    page.click('#undo'); assert snap() == before and page.is_disabled('#undo'), 'undo'
    page.click('.cell.lock'); assert snap() == before, 'single tap'
    page.click('#back'); done = page.locator('#nav button.done').count()
    assert page.locator('#nav button.perfect').count() == sum(not s.get('recorded') for s in sols), 'perfect marks'
    print(len(sols), 'levels played; failures:', fails, '; marked done:', done)

    # the editor
    page.goto(base + 'editor/'); page.wait_for_selector('#list .it'); page.wait_for_selector('#verdict .good')
    assert page.locator('#list .it').count() == len(sols), 'list'
    assert f"Fewest moves{sols[0]['moves'].__len__()}" in page.inner_text('#verdict').replace('\t', '').replace('\n', ''), 'first level verdict'
    page.click('#new'); page.wait_for_selector('#verdict .bad')                      # a blank board starts solved
    def tool(t, cell, arg=None):
        page.click(f'#palette button[data-t="{t}"]')
        if arg is not None: page.fill('#arg', str(arg))
        page.click(f'#board .cell[data-i="{cell}"]')
    # 4x4: a lock at 5 whose group must be turned white; a pinned black cell next to it forces the order
    tool('black', 5); tool('lock', 5); tool('black', 6); tool('pin', 6); tool('black', 0)
    page.wait_for_selector('#verdict .good'); v1 = page.inner_text('#verdict')
    tool('twin-a', 0); page.wait_for_selector('#verdict .bad'); assert 'pairs' in page.inner_text('#verdict'), 'twin check'
    tool('twin-a', 3); page.wait_for_selector('#verdict .good')
    tool('count', 5, 20); page.wait_for_selector('#verdict .bad')                    # more cells than the board has
    tool('count', 5, 4); page.wait_for_selector('#verdict .good')
    tool('wall', 15); tool('bridge', 14); tool('tunnel-P', 12); tool('tunnel-P', 2)
    page.wait_for_selector('#verdict .good')
    page.click('.sizes button[data-s="c+"]'); page.wait_for_selector('#verdict .good'); assert page.locator('#board .cell').count() == 20, 'resize'
    page.click('.sizes button[data-s="c-"]'); page.wait_for_selector('#verdict .good')
    # play the solver's answer in the editor
    page.click('#mode button[data-m="play"]'); page.click('#solve'); page.wait_for_selector('#status.ok', timeout=20000)
    page.click('#mode button[data-m="edit"]')
    # save as a spare, then give it a place that is taken, then delete it
    page.fill('#place', ''); page.click('#save'); page.wait_for_function("document.getElementById('note').textContent.startsWith('Saved')")
    lid = page.input_value('#lid'); f = root / 'levels' / (lid + '.json'); assert f.exists(), 'file written'
    saved = json.loads(f.read_text()); assert saved['best'] > 0 and saved['extra'][0][0] == 'a', saved
    assert page.locator('#list .it').count() == len(sols) + 1 and 'Spare' in page.inner_text('#list'), 'spare listed'
    index = lambda: json.loads((root / 'levels' / 'index.json').read_text())
    old = index()['levels']['A01']
    page.fill('#place', 'A01'); page.click('#save'); page.wait_for_function("document.getElementById('note').textContent.includes('is now a spare')")
    assert index()['levels']['A01'] == lid, 'placed'
    page.goto(base + '#A01'); page.wait_for_selector('#board[data-k="A01"]:not(.out)')          # the game now shows it
    assert page.locator('#board .cell').count() == 16 and page.locator('#board .deco.twin').count() == 2, 'game shows the new level'
    page.goto(base + 'editor/#' + lid); page.wait_for_selector(f'#list .it.on[data-id="{lid}"]')
    page.click('#del'); page.wait_for_function("document.getElementById('note').textContent.startsWith('Deleted')")
    assert not f.exists() and 'A01' not in index()['levels'], 'deleted'
    page.click(f'#list .it[data-id="{old}"]'); page.wait_for_selector('#verdict .good')
    page.fill('#place', 'A01'); page.click('#save'); page.wait_for_function("document.getElementById('note').textContent.startsWith('Saved')")
    assert index()['levels']['A01'] == old, 'restored'
    page.fill('#lid', 'newlevel')
    page.fill('#place', 'A99')
    page.click('#mode button[data-m="play"]')
    play(sols[0])
    assert 'Solution recorded.' in page.inner_text('#status'), 'manual solution recorded'
    assert page.input_value('#lid') == 'newlevel' and page.input_value('#place') == 'A99', 'recording preserves save destination'
    page.fill('#place', 'A01')
    print('editor: recording preserves the entered level ID and place')
    # the generator: the recipe of F05 (a double lock and bridges) for a few seconds
    page.select_option('#recipe', label='F05'); page.fill('#seconds', '6'); page.click('#gen')
    page.wait_for_function("document.getElementById('genNote').textContent.includes('Loaded the best one')", timeout=30000)
    page.wait_for_selector('#verdict .good'); assert page.locator('#board .cell').count() == 25 and '×2' in page.inner_text('#board'), 'generated board'
    assert page.input_value('#lid') == '', 'generated board is unsaved'
    # verify all
    page.evaluate("window.onbeforeunload = null"); page.click('#verifyAll')
    page.wait_for_function("document.getElementById('note').textContent.startsWith('All')", timeout=120000)
    assert page.locator('#list .res.good').count() == len(sols) and page.locator('#list .res.bad').count() == 0, 'verify all'
    print('editor: paint, checks, resize, play solution, save, place, delete, generate, verify all: ok')
    page.click('#new')
    page.click('.sizes button[data-s="r+"]')
    page.click('.sizes button[data-s="r+"]')
    tool('black', 5); tool('lock', 5)
    page.wait_for_function("document.getElementById('verdict').textContent.includes('2,000,000')", timeout=120000)
    assert page.is_disabled('#save') and 'Switch to Play' in page.inner_text('#verdict')
    page.click('#mode button[data-m="play"]')
    page.dblclick('#board .cell[data-i="5"]')
    page.wait_for_function("document.getElementById('verdict').textContent.includes('Solution recorded: 1 move')", timeout=120000)
    page.click('#solve'); page.wait_for_selector('#status.ok')
    page.click('#save'); page.wait_for_function("document.getElementById('note').textContent.startsWith('Saved')", timeout=120000)
    lid = page.input_value('#lid'); f = root / 'levels' / (lid + '.json')
    try:
        saved = json.loads(f.read_text())
        assert saved['sol'] == [['open', 5]] and saved['best'] == 1
        for invalid in ([], [['open', 0]], [['flip', -1]], [['bad', 5]], [['open', 5], ['flip', 0]]):
            response = page.request.put(base + 'editor/api/levels/' + lid, data={**saved, 'sol': invalid})
            assert response.status == 400 and 'recorded solution is invalid' in response.json()['error']
            assert json.loads(f.read_text()) == saved
        page.reload()
        page.click(f'#list .it[data-id="{lid}"]')
        page.wait_for_function("document.getElementById('verdict').textContent.includes('Solution recorded')", timeout=120000)
        page.click('#mode button[data-m="edit"]')
        tool('black', 0)
        page.wait_for_function("document.getElementById('verdict').textContent.includes('Switch to Play')", timeout=120000)
        assert page.is_disabled('#save')
    finally:
        page.request.delete(base + 'editor/api/levels/' + lid)
    print('editor: capped search, demonstrated solution, playback, save, invalid replay rejection, and invalidation: ok')
    print('page errors:', errs)
    b.close()
finally:
  server.terminate()
