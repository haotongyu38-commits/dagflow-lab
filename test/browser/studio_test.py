"""Optional browser regression: pip install playwright; install Chromium or set CHROMIUM.
Usage: python test/browser/studio_test.py /path/to/export /path/to/benchmark.csv
"""
from pathlib import Path
import os, sys, tempfile
from playwright.sync_api import sync_playwright, expect
root = Path(__file__).resolve().parents[2]
bundle, benchmark = Path(sys.argv[1]), Path(sys.argv[2])
files = sorted(bundle.glob('*.csv'))
with sync_playwright() as p, tempfile.TemporaryDirectory() as temp:
    browser = p.chromium.launch(executable_path=os.environ.get('CHROMIUM', '/usr/bin/chromium'), args=['--no-sandbox'])
    page = browser.new_page(viewport={'width': 1440, 'height': 1080})
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    # Inline the exact local script for sandboxed browser tests (no network).
    html=(root/'visualization/dashboard.html').read_text()
    script=(root/'visualization/dashboard.js').read_text()
    page.set_content(html.replace('<script src="dashboard.js"></script>', '<script>'+script+'</script>'))
    page.locator('#bundle').set_input_files(files)
    expect(page.locator('#status')).to_contain_text('已载入 6 个文件')
    expect(page.locator('#cards')).to_contain_text('88.9%')
    expect(page.locator('#graph g[role=button]')).to_have_count(15)
    page.locator('#graph g[aria-label^="J12 "]').click()
    expect(page.locator('#detail')).to_contain_text('J09、J10、J11')
    page.locator('#criticalOnly').check()
    expect(page.locator('#graph g[role=button]')).to_have_count(7)
    page.locator('#criticalOnly').uncheck()
    page.locator('#search').fill('J03')
    expect(page.locator('#taskTable tbody tr')).to_have_count(1)
    page.locator('#search').fill('')
    page.locator('#time').fill('4')
    expect(page.locator('#timeLabel')).to_have_text('4 / 36')
    page.locator('#play').click()
    expect(page.locator('#timeLabel')).not_to_have_text('4 / 36')
    page.locator('#play').click()
    page.locator('#bench').set_input_files(benchmark)
    expect(page.locator('#benchmark tbody tr')).to_have_count(3)
    # Reject incomplete/mismatched export without replacing the previous view.
    page.locator('#bundle').set_input_files([bundle/'tasks.csv'])
    expect(page.locator('#status')).to_contain_text('导入失败')
    expect(page.locator('#graph g[role=button]')).to_have_count(15)
    corrupt=Path(temp)/'schedule.csv';corrupt.write_text((bundle/'schedule.csv').read_text().replace(',0,0,4,0',',0,0,5,0',1))
    page.locator('#bundle').set_input_files([corrupt if x.name=='schedule.csv' else x for x in files])
    expect(page.locator('#status')).to_contain_text('导入失败')
    page.locator('#bundle').set_input_files([bundle/'tasks.csv',bundle/'deps.csv'])
    expect(page.locator('#status')).to_contain_text('仅任务图')
    expect(page.locator('#play')).to_be_disabled()
    expect(page.locator('#timeLabel')).to_have_text('—')
    # Cyclic graph-only data can be inspected, not scheduled.
    bad=Path(temp)/'deps.csv';bad.write_text((bundle/'deps.csv').read_text()+'J15,J01\n')
    page.locator('#bundle').set_input_files([bundle/'tasks.csv',bad])
    expect(page.locator('#graphNote')).to_contain_text('存在循环依赖')
    page.locator('#bundle').set_input_files(files)
    expect(page.locator('#status')).to_contain_text('已载入 6 个文件')
    assert not errors, errors
    page.screenshot(path=str(root/'output/studio-desktop.png'), full_page=True)
    page.set_viewport_size({'width':390,'height':844})
    page.screenshot(path=str(root/'output/studio-mobile.png'), full_page=True)
    assert page.evaluate('document.documentElement.scrollWidth <= innerWidth'), 'mobile page overflow'
    browser.close()
print('Studio browser test passed: import, graph, critical filter, selection, search, playback, benchmark, invalid import, cycle, mobile layout')
