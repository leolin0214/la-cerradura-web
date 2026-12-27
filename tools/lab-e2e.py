import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
from urllib.error import URLError
from urllib.request import urlopen
import time

from playwright.sync_api import expect, sync_playwright

root = Path(__file__).resolve().parent.parent
solutions = json.loads(subprocess.check_output(['node', 'tools/lab-verify.js', '--json'], cwd=root))
levels = {level['id']: level for level in json.loads((root / 'lab-levels.json').read_text())}
base = 'http://127.0.0.1:8792/'
screens = Path(sys.argv[1]) if len(sys.argv) > 1 else None

with tempfile.TemporaryDirectory() as test_dir:
    server = subprocess.Popen(['node', 'tools/server.js', '--lab', '8792'], cwd=root,
                              env={**os.environ, 'REPORT_FILE': str(Path(test_dir) / 'reports.jsonl')})
    try:
        for _ in range(50):
            try:
                with urlopen(base, timeout=1):
                    break
            except URLError:
                if server.poll() is not None:
                    raise
                time.sleep(.1)
        with sync_playwright() as playwright:
            browser = playwright.chromium.launch()
            page = browser.new_page(viewport={'width': 1360, 'height': 900}, reduced_motion='reduce')
            errors = []
            page.on('pageerror', lambda err: errors.append(str(err)))
            page.clock.install()
            page.goto(base)
            for ids in (dict(level='A01', id='campaign-level'),
                        dict(level='R01', id='lab-r02')):
                response = page.request.post(base + 'api/report',
                                             data=dict(difficulty=5, interestingness=0, **ids))
                assert response.status == 400 and response.json() == {'error': 'Expected a valid lab level and matching id.'}
            assert page.request.get(base + 'api/reports').json() == {'reports': []}
            expect(page.locator('#menu .brand')).to_have_text('La Cerradura · Rules Lab')
            expect(page.locator('#nav button')).to_have_count(len(solutions))
            shot_ids = {'M01', *[next(sol['id'] for sol in reversed(solutions) if sol['rule'] == rule)
                                 for rule in ('free', 'freeBlocks')]}
            for sol in solutions:
                level = levels[sol['id']]
                chapter = page.locator('.chap').filter(has=page.locator('.cletter', has_text=sol['id'][0]))
                chapter.get_by_role('button', name=str(int(sol['id'][1:])), exact=True).click()
                expect(page.locator('#board')).to_have_attribute('data-k', sol['id'])
                expect(page.locator('#count')).to_have_text(f"Moves 0 · best {sol['best']}")
                expect(page.locator('#rulesBox')).to_be_visible()
                free_hands = sol['rule'] in ('free', 'freeBlocks')
                if free_hands:
                    expect(page.locator('#rules')).to_contain_text('Best counts all hand flips and lock openings.')
                    expect(page.locator('#board .locked')).to_have_count(0)
                if sol['rule'] == 'freeBlocks':
                    expect(page.locator('#board .bridge')).to_have_count(sum(row.count('=') for row in level['grid']))
                    expect(page.locator('#board .twin')).to_have_count(2 * len(level.get('twins', [])))
                if sol['id'] == 'G03':
                    counter = page.locator('#labLocks [data-lab-lock="0"]')
                    expect(counter).to_have_text('Open A (3 / 5)')
                    expect(counter).to_be_disabled()
                if screens and sol['id'] in shot_ids:
                    page.screenshot(path=screens / f"lab-original-{sol['id']}.png", animations='disabled')
                page.clock.run_for(1100)
                expect(page.locator('#timer')).to_have_text('0:01')
                opened = set()
                def tile(i):
                    return page.locator(f'#board [data-i="{i}"]')
                for step, action in enumerate(sol['path']):
                    i = action['i']
                    if action['type'] == 'flip':
                        tile(i).click()
                    elif free_hands or (sol['rule'] == 'latch' and i in opened):
                        page.locator(f'#labLocks [data-lab-lock="{i}"]').click()
                    else:
                        lock = level['locks'][i]
                        shift = lock.get('shift')
                        tile(shift['to'] if shift and shift['by'] in opened else lock['at']).dblclick()
                    if action['type'] == 'lock':
                        opened.symmetric_difference_update({i})
                    if step == 0 and sol['id'] == 'R01':
                        expect(tile(level['locks'][0]['at']).locator('.labUnlatched')).to_have_count(1)
                        page.evaluate("window.dispatchEvent(new HashChangeEvent('hashchange'))")
                        expect(tile(level['locks'][0]['at']).locator('.labUnlatched')).to_have_count(1)
                        expect(page.locator('#undo')).to_be_enabled()
                        expect(page.locator('#count')).to_have_text("Moves 1 · best 3")
                        expect(page.locator('#timer')).to_have_text('0:01')
                        anchor = tile(level['locks'][0]['at'])
                        expect(anchor).not_to_have_class(re.compile(r'\bwhite\b'))
                        anchor.click()
                        expect(anchor).to_have_class(re.compile(r'\bwhite\b'))
                        expect(page.locator('#count')).to_have_text('Moves 2 · best 3')
                        page.locator('#undo').click()
                        expect(anchor).not_to_have_class(re.compile(r'\bwhite\b'))
                        expect(page.locator('#count')).to_have_text('Moves 1 · best 3')
                    if step == 0 and sol['id'] == 'M01':
                        expect(tile(8).locator('.padlock:not(.gone) .num')).to_have_text('B')
                        expect(tile(11).locator('.padlock.gone')).to_have_count(1)
                    if sol['id'] == 'G03' and action['type'] == 'lock' and i == 1:
                        expect(counter).to_have_text('Open A (5 / 5)')
                        expect(counter).to_be_enabled()
                expect(page.locator('#status')).to_contain_text('Perfect.')
                now = page.locator('#timer').inner_text()
                page.clock.run_for(1000)
                expect(page.locator('#timer')).to_have_text(now)
                if sol is solutions[0]:
                    page.locator('#report').click()
                    expect(page.locator('#feedbackNote')).to_have_text('Feedback sent. Thanks!')
                    rows = page.request.get(base + 'api/reports').json()['reports']
                    assert len(rows) == 1 and rows[0]['level'] == sol['id'] and rows[0]['solved']
                    assert rows[0]['moves'] == rows[0]['best'] == sol['best']
                page.locator('#undo').click()
                expect(page.locator('#status.ok')).to_have_count(0)
                page.locator('#reset').click()
                expect(page.locator('#timer')).to_have_text('0:00')
                page.locator('#back').click()
                expect(page.locator('#menu')).to_be_visible()
            page.set_viewport_size({'width': 1024, 'height': 600})
            page.goto(base + '#M02')
            expect(page.locator('#board')).to_have_attribute('data-k', 'M02')
            card = page.locator('#rulesBox')
            expect(card).to_be_visible()
            board_box = page.locator('#board').bounding_box()
            card_box = card.bounding_box()
            assert board_box['y'] + board_box['height'] <= card_box['y']
            tile(levels['M02']['locks'][0]['at']).dblclick()
            expect(page.locator('#count')).to_have_text('Moves 1 · best 4')
            if screens:
                page.screenshot(path=screens / 'lab-M02-1024x600.png', animations='disabled')
            assert not errors, errors
            browser.close()
            print(f"{len(solutions)} lab levels played at best; released lock flips, same-level progress, timer, undo/reset, campaign report rejection and lab report readback OK; M02 board unobstructed at 1024×600; page errors: {errors}")
    finally:
        server.terminate()
        server.wait()
