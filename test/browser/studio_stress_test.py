"""Extra browser tests: pass normal and 501-task C++ export directories and a benchmark CSV."""
from pathlib import Path
import os, sys
from playwright.sync_api import sync_playwright, expect
root = Path(__file__).resolve().parents[2]
normal, large, bench = map(Path, sys.argv[1:4])
with sync_playwright() as p:
    browser = p.chromium.launch(executable_path=os.environ.get('CHROMIUM', '/usr/bin/chromium'), args=['--no-sandbox'])
    page = browser.new_page(viewport={'width': 390, 'height': 844})
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    html = root/'visualization/dashboard.html'
    try:
        page.goto(html.as_uri(), timeout=5000)
        assert page.evaluate('typeof parseBundle === "function"')
        mode = 'file://'
    except Exception:
        page.close()
        page = browser.new_page(viewport={'width': 390, 'height': 844})
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.set_content(html.read_text().replace('<script src="dashboard.js"></script>', '<script>'+(root/'visualization/dashboard.js').read_text()+'</script>'))
        mode = 'inline fallback'
    def files(folder): return sorted(folder.glob('*.csv'))
    def payload(name, content): return {'name': name, 'mimeType': 'text/csv', 'buffer': content}
    def load(folder):
        page.locator('#bundle').set_input_files(files(folder))
        expect(page.locator('#status')).to_contain_text('已载入 6 个文件')
    load(normal)
    expect(page.locator('#timeLabel')).to_have_text('36 / 36')
    # Real invalid bytes, not replacement characters: strict TextDecoder must reject.
    for value in [b'id,name,duration,priority\nA,\xff,1,1\n', b'id,name,duration,priority\nA,foo\x00bar,1,1\n', b'"id,name",duration,priority\nA,x,1,1\n']:
        page.locator('#bundle').set_input_files([payload('tasks.csv', value), payload('deps.csv', b'from,to\n')])
        expect(page.locator('#status')).to_contain_text('导入失败')
        expect(page.locator('#timeLabel')).to_have_text('36 / 36')
    load(large)
    expect(page.locator('#timeLabel')).to_have_text('251 / 251')
    expect(page.locator('#play')).to_be_disabled()
    expect(page.locator('#graphNote')).to_contain_text('上限')
    page.locator('#search').fill('T500')
    expect(page.locator('#taskTable tbody tr')).to_have_count(1)
    page.locator('#taskTable tbody tr').click()
    expect(page.locator('#taskSelect')).to_have_value('T500')
    expect(page.locator('#detail')).to_contain_text('T500')
    page.locator('#reset').click()
    expect(page.locator('#taskSelect')).to_have_value('')
    page.locator('#bench').set_input_files(bench)
    expect(page.locator('#benchmark tbody tr')).to_have_count(3)
    # Bad build P95, fractional task count, impossible peak; reject each.
    raw = bench.read_text().splitlines()
    for index, value in [(1,'1.5'), (3,'999999'), (8,'0')]:
        row = raw[1].split(','); row[index] = value
        content = ('\n'.join([raw[0], ','.join(row)])+'\n').encode()
        page.locator('#bench').set_input_files(payload('bad.csv',content))
        expect(page.locator('#benchmark')).to_contain_text('导入失败')
    load(normal)
    expect(page.locator('#play')).to_be_enabled()
    expect(page.locator('#timeLabel')).to_have_text('36 / 36')
    assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
    assert not errors, errors
    browser.close()
print('Studio extra tests passed:', mode, 'invalid UTF-8/NUL/header; 501-task limit, selection, benchmark, recovery')
