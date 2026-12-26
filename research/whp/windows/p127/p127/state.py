from pathlib import Path
import sys,json
r=Path('build/p127')
for name in sys.argv[1:]:
 p=r/name
 if not p.is_dir():continue
 log=(r/(name+'.log')).read_bytes().decode('utf-8','replace').splitlines()
 print(name,'; '.join(line[:105] for line in log[:9] if line.strip())[:255] or 'running')
 for f in p.glob('**/386-dosonly*.observer.txt'):
  print([a for a in f.read_text(errors='ignore').splitlines() if a.startswith(('exit=','result='))][:2])
 for k in ('wav','midi'):
  f=p/k/'audio-output.txt'
  if f.exists():print(k,f.read_text().splitlines()[-1][:62])
 if (p/'copy/mapper-receipt.json').is_file():print('MPU selected')
 t=r/(name+'.cpu')
 if t.is_file():
  print([a for a in t.read_text().splitlines() if a.startswith(('divide at','return54 '))][-1:])
f=Path('O:/tmp/WHP4C4/cpu.log')
if f.is_file():
 raw=f.read_bytes()
 print('Live',len(raw),[a for a in raw.splitlines() if a.startswith((b'divide at',b'return54 '))][-1:])
print((r/'results.jsonl').read_text().splitlines()[-1])
