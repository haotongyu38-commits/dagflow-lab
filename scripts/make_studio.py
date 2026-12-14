#!/usr/bin/env python3
"""Build an offline, single-file Studio with a real C++ export embedded as a demo."""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FILES = ('tasks.csv', 'deps.csv', 'schedule.csv', 'metrics.csv', 'critical.csv', 'comparison.csv')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('bundle', type=Path, help='Directory of six CSV files exported by dagflow')
    parser.add_argument('output', type=Path, help='New HTML output path (will not overwrite)')
    args = parser.parse_args()
    payload = {name: (args.bundle / name).read_text(encoding='utf-8') for name in FILES}
    # Escape HTML-sensitive characters before inserting the JSON into a script element.
    embedded = json.dumps(payload, ensure_ascii=True).replace('<', '\\u003c').replace('>', '\\u003e').replace('&', '\\u0026')
    html = (ROOT / 'visualization/dashboard.html').read_text(encoding='utf-8')
    js = (ROOT / 'visualization/dashboard.js').read_text(encoding='utf-8')
    marker = '<script src="dashboard.js"></script>'
    anchor = '<h2>01 / 导入数据</h2>'
    if html.count(marker) != 1 or html.count(anchor) != 1:
        raise RuntimeError('Studio template changed; check the standalone generator')
    if '</script' in js.lower():
        raise RuntimeError('Unsafe script terminator in dashboard.js')
    setup = '''\nconst embeddedDemo = new Map(Object.entries(%s));
function openDemo() {
  ++loadToken;
  try {
    const next = parseBundle(embeddedDemo);
    data = next; render();
    $('status').className = 'ok';
    $('status').textContent = '已载入内置 C++ 实测示例；可导入自己的 CSV 替换。';
  } catch(e) { $('status').className='error'; $('status').textContent='内置数据无效：'+e.message; }
}
$('demo').addEventListener('click', openDemo);
openDemo();\n''' % embedded
    html = html.replace(anchor, anchor + '<button id="demo" type="button">恢复内置示例</button>')
    html = html.replace(marker, '<script>' + js + setup + '</script>')
    with args.output.open('x', encoding='utf-8', newline='\n') as f:
        f.write(html)
    print(args.output)


if __name__ == '__main__':
    main()
