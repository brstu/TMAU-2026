import json, re
from pathlib import Path
p=Path('doc/readme.md')
d=json.loads(Path('build/coverage/summary.json').read_text(encoding='utf-8'))
log=Path('build/test_results.txt').read_text(encoding='utf-8',errors='replace')
m=re.search(r'(\d+)% tests passed, (\d+) tests failed out of (\d+)',log)
rows=['| Модуль | Строки | Функции |','|---|---:|---:|']
for f in d.get('files',[]): rows.append(f"| {f['filename']} | {f.get('line_percent',0)}% | {f.get('function_percent',0)}% |")
rows.append(f"| **Итого** | **{d.get('line_percent',0)}%** | **{d.get('function_percent',0)}%** |")
body='\n'.join(rows)
if m: body=f'Пройдено: {int(m[3])-int(m[2])}/{m[3]} ({m[1]}% успешно).\n\n'+body
text=p.read_text(encoding='utf-8'); text=re.sub(r'<!-- COVERAGE START -->.*?<!-- COVERAGE END -->',lambda _: '<!-- COVERAGE START -->\n'+body+'\n<!-- COVERAGE END -->',text,flags=re.S); p.write_text(text,encoding='utf-8')
