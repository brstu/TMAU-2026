import json, re
from pathlib import Path
p=Path('doc/readme.md')
d=json.loads(Path('build/coverage/summary.json').read_text(encoding='utf-8'))
log=Path('build/test_results.txt').read_text(encoding='utf-8',errors='replace')
m=None
for line in log.splitlines():
    if '% tests passed, ' in line:
        m=re.fullmatch(r'[ \t]*(\d+)% tests passed, (\d+) tests failed out of (\d+)[ \t]*',line)
        if m:
            break
rows=['| Модуль | Строки | Функции |','|---|---:|---:|']
for f in d.get('files',[]): rows.append(f"| {f['filename']} | {f.get('line_percent',0)}% | {f.get('function_percent',0)}% |")
rows.append(f"| **Итого** | **{d.get('line_percent',0)}%** | **{d.get('function_percent',0)}%** |")
body='\n'.join(rows)
if m: body=f'Пройдено: {int(m[3])-int(m[2])}/{m[3]} ({m[1]}% успешно).\n\n'+body
text=p.read_text(encoding='utf-8')
start='<!-- COVERAGE START -->'
end='<!-- COVERAGE END -->'
before, marker, remainder=text.partition(start)
if marker:
    _, closing, after=remainder.partition(end)
    if closing:
        text=before+start+'\n'+body+'\n'+end+after
        p.write_text(text,encoding='utf-8')
