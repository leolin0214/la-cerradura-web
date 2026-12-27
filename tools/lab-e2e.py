import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from urllib.error import URLError
from urllib.request import urlopen
import time

from playwright.sync_api import expect, sync_playwright

root = Path(__file__).resolve().parent.parent
solutions = json.loads(subprocess.check_output(['node', 'tools/lab-verify.js', '--json'], cwd=root))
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
            page = browser.new_page(viewport={'width': 1200, 'height': 900})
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
            seen = set()
            for sol in solutions:
                if sol['rule'] not in seen:
                    if seen:
                        page.locator('#variants button').nth(len(seen)).click()
                    seen.add(sol['rule'])
                else:
                    page.locator('#levels').get_by_role('button', name=sol['id'], exact=True).click()
                expect(page.locator('#level-name')).to_contain_text(sol['id'])
                expect(page.locator('#moves')).to_have_text(f"0 moves · Best {sol['best']}")
                if screens and sol['id'].endswith('01'):
                    page.screenshot(path=screens / f"lab-{sol['rule']}-first.png")
                page.clock.run_for(1100)
                expect(page.locator('#timer')).to_have_text('0:01')
                for step, action in enumerate(sol['path']):
                    prefix = 'tile' if action['type'] == 'flip' else 'lock'
                    page.locator(f"#{prefix}-{action['i']}").click()
                    if step == 0 and sol['id'] == 'R01':
                        expect(page.locator('#lock-0')).to_have_text('Close A')
                        page.evaluate("window.addEventListener('hashchange', () => document.body.dataset.hashHandled = 'yes', {once: true})")
                        page.get_by_role('button', name='R01', exact=True).click()
                        expect(page.locator('body')).to_have_attribute('data-hash-handled', 'yes')
                        expect(page.locator('#lock-0')).to_have_text('Close A')
                        expect(page.locator('#undo')).to_be_enabled()
                        expect(page.locator('#moves')).to_have_text("1 moves · Best 3")
                        expect(page.locator('#timer')).to_have_text('0:01')
                    if step == 0 and sol['id'] == 'M01':
                        expect(page.locator('#tile-8')).to_have_text('B')
                        expect(page.locator('#tile-11')).to_have_text('')
                expect(page.locator('#status')).to_have_text('Perfect!')
                now = page.locator('#timer').inner_text()
                page.clock.run_for(1000)
                expect(page.locator('#timer')).to_have_text(now)
                if sol is solutions[0]:
                    page.locator('#report').click()
                    expect(page.locator('#report-note')).to_have_text('Feedback sent. Thanks!')
                    rows = page.request.get(base + 'api/reports').json()['reports']
                    assert len(rows) == 1 and rows[0]['level'] == sol['id'] and rows[0]['solved']
                    assert rows[0]['moves'] == rows[0]['best'] == sol['best']
                page.locator('#undo').click()
                expect(page.locator('#status')).to_be_empty()
                page.locator('#reset').click()
                expect(page.locator('#timer')).to_have_text('0:00')
            assert not errors, errors
            browser.close()
            print(f"{len(solutions)} lab levels played at best; same-level progress, timer, undo/reset, campaign report rejection and lab report readback OK; page errors: {errors}")
    finally:
        server.terminate()
        server.wait()
