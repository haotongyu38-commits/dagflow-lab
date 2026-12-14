"""Exercise the generated single-file Studio, including a real local-file navigation if permitted."""
import os
import sys
from pathlib import Path
from playwright.sync_api import sync_playwright, expect, Error

html, bundle = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
with sync_playwright() as p:
    browser = p.chromium.launch(executable_path=os.environ.get('CHROMIUM', '/usr/bin/chromium'), args=['--no-sandbox'])
    page = browser.new_page(viewport={'width': 1280, 'height': 900})
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    try:
        page.goto(html.as_uri(), wait_until='load', timeout=5000)
        print('Local file navigation: PASS')
    except Error as e:
        print('Local file navigation unavailable; testing the identical standalone HTML with set_content:', str(e).splitlines()[0])
        page.close()
        page = browser.new_page(viewport={'width': 1280, 'height': 900})
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.set_content(html.read_text(encoding='utf-8'))
    expect(page.locator('#status')).to_contain_text('已载入内置 C++ 实测示例')
    expect(page.locator('#cards')).to_contain_text('88.9%')
    expect(page.locator('#graph g[role=button]')).to_have_count(15)
    page.locator('#bundle').set_input_files([bundle/'tasks.csv', bundle/'deps.csv'])
    expect(page.locator('#status')).to_contain_text('仅任务图')
    expect(page.locator('#play')).to_be_disabled()
    page.locator('#demo').click()
    expect(page.locator('#status')).to_contain_text('已载入内置 C++ 实测示例')
    expect(page.locator('#play')).to_be_enabled()
    page.locator('#criticalOnly').check()
    expect(page.locator('#graph g[role=button]')).to_have_count(7)
    page.set_viewport_size({'width':390,'height':844})
    assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
    assert not errors, errors
    browser.close()
print('Standalone Studio: embedded demo, graph-only import, restore, critical filter, mobile PASS')
