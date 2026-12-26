import re, pathlib, subprocess, concurrent.futures, os
from collections import Counter
d=pathlib.Path.cwd()
out=d/'survey'
out.mkdir(exist_ok=True)
lines=(d/'whole.log').read_text().splitlines()
os.chdir(d.parent/'.ninja/whp64')
def call(item):
 i,l=item
 if 'cl.exe"' not in l or '\\ccpu386\\' in l.split(' -c ')[-1]:return
 cmd=re.sub(r'/Fo\S+ /Fd\S+ /FS','/Zs',l).replace('/showIncludes','')
 with (out/f'{i}.txt').open('w') as f:
  f.write(l.split(' -c ')[-1]+'\n');f.flush()
  return subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT,timeout=50).returncode
for i,l in enumerate(lines):
 if 'midl.exe' in l.lower() or 'render.cmake' in l.lower():
  with (out/f'g{i}.log').open('w') as f:
   subprocess.run(l,stdout=f,stderr=subprocess.STDOUT,timeout=30)
with concurrent.futures.ThreadPoolExecutor(3) as pool:print(Counter(pool.map(call,enumerate(lines))))
