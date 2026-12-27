# python3 tools/e2e.py  — starts tools/server.js --admin, plays every level in headless Chromium with the solver's answers,
# then uses the editor: paint, solve, generate, save, delete (needs playwright). Leaves the level files as they were.
import json, os, subprocess, pathlib, tempfile, time
from playwright.sync_api import expect, sync_playwright
root = pathlib.Path(__file__).resolve().parent.parent
sols = json.loads(subprocess.check_output(['node', 'tools/verify.js', '--json'], cwd=root))
reports = tempfile.TemporaryDirectory()
report_file = pathlib.Path(reports.name) / 'reports.jsonl'
server = subprocess.Popen(['node', 'tools/server.js', '--admin', '8791'], cwd=root, stdout=subprocess.DEVNULL,
                          env={**os.environ, 'REPORT_FILE': str(report_file)}); time.sleep(1)
base = 'http://localhost:8791/'
try:
  with sync_playwright() as p:
    b = p.chromium.launch(); context = b.new_context(viewport={'width': 1300, 'height': 900})
    page = context.new_page(); errs = []; fails = []
    page.on('pageerror', lambda e: errs.append(str(e)))
    page.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None)
    page.on('dialog', lambda d: d.accept())
    page.goto(base); page.wait_for_selector('#nav button')
    def play(s):
        for what, cell in s['moves']:
            if what == 'open': page.click(f'#lockControls [data-open-cell="{cell}"]')
            else: page.click(f'#board .cell[data-i="{cell}"]')

    page.clock.install()
    first = sols[0]
    page.locator('#nav button').first.click()
    timer = page.locator('#timer')
    difficulty = page.get_by_role('slider', name='Difficulty', exact=True)
    interestingness = page.get_by_role('slider', name='Interestingness', exact=True)
    submit = page.get_by_role('button', name='Report', exact=True)
    expect(submit).to_be_enabled()
    assert page.request.get(base + 'api/reports').json() == {'reports': []}
    valid = {'level': first['slot'], 'difficulty': 1, 'interestingness': 10}
    response = page.request.post(base + 'api/report', headers={'Content-Type': 'text/plain'}, data=valid)
    assert response.status == 415 and response.json() == {'error': 'Content-Type must be application/json'}
    for origin in ('https://elsewhere.example', 'null'):
        response = page.request.post(base + 'api/report', headers={'Origin': origin}, data=valid)
        assert response.status == 403 and response.json() == {'error': 'cross-origin request rejected'}
    assert page.request.post(base + 'api/report', headers={'Content-Type': 'application/json'}, data='{').status == 400
    for invalid in ({'level': ''}, {'difficulty': 0}, {'difficulty': 11}, {'interestingness': -11}, {'interestingness': 11}, {'difficulty': 1.5}, {'interestingness': '0'}, {'interestingness': None}):
        assert page.request.post(base + 'api/report', data={**valid, **invalid}).status == 400
    expect(difficulty).to_have_value('5')
    expect(interestingness).to_have_value('0')
    expect(timer).to_have_text('0:00')
    page.clock.run_for(1200)
    expect(timer).to_have_text('0:01')
    page.click('#reset')
    expect(timer).to_have_text('0:00')
    play(first)
    expect(page.locator('#status')).to_contain_text('Perfect')
    assert page.locator('#lockControls button:enabled').count() == 0
    won_time = timer.inner_text()
    page.clock.run_for(1300)
    expect(timer).to_have_text(won_time)

    difficulty.press('Home')
    difficulty.press('ArrowRight')
    expect(page.locator('#difficultyScore')).to_have_text('2')
    expect(page.locator('#board')).to_have_attribute('data-k', first['slot'])
    difficulty.press('Home')
    interestingness.press('End')
    expect(page.locator('#difficultyScore')).to_have_text('1')
    expect(page.locator('#interestingnessScore')).to_have_text('10')
    with page.expect_response(base + 'api/report') as response:
        submit.click()
    report = response.value.json()['report']
    assert response.value.ok and all(report[key] == value for key, value in valid.items())
    assert report['time'] == won_time and report['moves'] == report['best'] == len(first['moves'])
    assert report['timeMs'] >= 0 and report['solved'] and report['id'] and report['at']
    expect(page.locator('#feedbackNote')).to_have_text('Feedback sent. Thanks!')
    assert page.request.get(base + 'api/reports').json() == {'reports': [report]}

    cap = 1024 * 1024
    stored = report_file.read_bytes()
    multibyte = {**valid, 'level': 'É01'}
    line = (json.dumps(multibyte, ensure_ascii=False, separators=(',', ':')) + '\n').encode()
    padding = cap - len(stored) - len(line)
    report_file.write_bytes(stored[:-1] + b' ' * (padding + 1) + b'\n')
    response = page.request.post(base + 'api/report', data=multibyte)
    assert response.status == 413 and response.json() == {'error': 'report storage full'}
    assert report_file.stat().st_size == cap - len(line) + 1
    report_file.write_bytes(stored[:-1] + b' ' * padding + b'\n')
    assert page.request.post(base + 'api/report', data=multibyte).ok
    assert report_file.stat().st_size == cap
    report_file.write_bytes(stored)

    page.click('#nextlv')
    expect(submit).to_be_enabled()
    expect(timer).to_have_text('0:00')
    expect(difficulty).to_have_value('5')
    expect(interestingness).to_have_value('0')
    page.click('#back')
    menu_time = timer.text_content()
    page.clock.run_for(1200)
    assert timer.text_content() == menu_time
    page.goto(base + '#' + first['slot'])
    page.reload()
    expect(difficulty).to_have_value('1')
    expect(interestingness).to_have_value('10')
    page.route(base + 'api/report', lambda route: route.fulfill(content_type='text/html', body='<h1>Static host</h1>'))
    difficulty.press('End')
    interestingness.press('Home')
    submit.click()
    expect(page.locator('#feedbackNote')).to_have_text('Saved on this device only.')
    assert page.evaluate("JSON.parse(localStorage.getItem('lock.feedback'))")[report['id']] == {'difficulty': 10, 'interestingness': -10}

    second = sols[1]
    other = context.new_page()
    other.goto(base + '#' + second['slot'])
    other.get_by_role('button', name='Report', exact=True).click()
    expect(other.locator('#feedbackNote')).to_have_text('Feedback sent. Thanks!')
    other.close()
    difficulty.press('Home')
    submit.click()
    expect(page.locator('#feedbackNote')).to_have_text('Saved on this device only.')
    first_scores = {'difficulty': 1, 'interestingness': -10}
    assert page.evaluate("JSON.parse(localStorage.getItem('lock.feedback'))") == {
        report['id']: first_scores, second['id']: {'difficulty': 5, 'interestingness': 0},
    }
    page.evaluate("localStorage.setItem('lock.feedback', '{')")
    submit.click()
    expect(page.locator('#feedbackNote')).to_have_text('Saved on this device only.')
    assert page.evaluate("JSON.parse(localStorage.getItem('lock.feedback'))") == {report['id']: first_scores}
    page.unroute(base + 'api/report')
    page.click('#back')
    print('feedback: timer advances, resets, stops and switches; score bounds, submission, persistence and local fallback: ok')
    print('review fixes: request headers, UTF-8 storage cap, cross-tab feedback merge and malformed storage recovery: ok')

    for s in sols:
        page.evaluate(f"location.hash='#{s['slot']}'"); page.wait_for_selector(f'#board[data-k="{s["slot"]}"]:not(.out)')
        play(s)
        if 'Perfect' not in page.inner_text('#status'): fails.append(s['slot'])
    # undo on the second level, and a single tap must not open a lock
    snap = lambda: page.evaluate("[...document.querySelectorAll('#board .cell, #board .padlock')].map(e => e.className.replace(' pop', '').replace(' shake', '')).join('|')")
    page.evaluate("location.hash='#A02'"); page.wait_for_selector('#board[data-k="A02"]:not(.out)'); before = snap()
    what, cell = sols[1]['moves'][0]
    page.click(f'#lockControls [data-open-cell="{cell}"]') if what == 'open' else page.click(f'.cell[data-i="{cell}"]')
    assert snap() != before, 'move'
    page.click('#undo'); assert snap() == before and page.is_disabled('#undo'), 'undo'
    anchor = page.locator('.cell.lock').first
    anchor_cell = anchor.get_attribute('data-i')
    expect(anchor.locator('.num')).to_have_text('A')
    anchor.click()
    assert snap() != before, 'single tap flips the anchor'
    expect(page.locator('.cell.lock').first).to_have_attribute('data-i', anchor_cell)
    expect(page.get_by_role('button', name='Open A', exact=True)).to_be_enabled()
    page.click('#undo'); assert snap() == before, 'undo anchor flip'
    page.evaluate("location.hash='#I01'"); page.wait_for_selector('#board[data-k="I01"]:not(.out)')
    shade = page.get_by_role('button', name='Open A', exact=True)
    expect(shade).to_be_disabled()
    page.locator('.cell[data-i="0"]').click()
    expect(shade).to_be_enabled()
    shade.click()
    expect(page.get_by_role('button', name='Opened A', exact=True)).to_be_disabled()
    page.click('#undo')
    expect(shade).to_be_enabled()
    page.click('#reset')
    expect(shade).to_be_disabled()
    page.click('#back'); done = page.locator('#nav button.done').count()
    assert page.locator('#nav button.perfect').count() == len(sols), 'perfect marks'
    print(len(sols), 'levels played; failures:', fails, '; marked done:', done)

    # the editor
    page.goto(base + 'editor/'); page.wait_for_selector('#list .it'); page.wait_for_selector('#verdict .good')
    assert page.locator('#list .it').count() == len(sols), 'list'
    assert f"Fewest moves{sols[0]['moves'].__len__()}" in page.inner_text('#verdict').replace('\t', '').replace('\n', ''), 'first level verdict'
    page.click('#new'); page.wait_for_selector('#verdict .bad')                      # a blank board starts solved
    page.click('#mode button[data-m="play"]'); expect(page.locator('#lockControls')).to_be_hidden()
    page.click('#mode button[data-m="edit"]')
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
    tool('wall', 15); tool('bridge', 14); tool('crack', 13); tool('tunnel-P', 12); tool('tunnel-P', 2)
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
    print('page errors:', errs)
    b.close()
finally:
  server.terminate()
  server.wait()
  reports.cleanup()
