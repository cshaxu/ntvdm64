# Save only scripts and compact receipts, never mounted disks, hives or music.
from pathlib import Path
import json,sys,hashlib,shutil,difflib,subprocess
b=Path('build')
base=b/'p127'
p=b/'p132'
out=Path('research/whp/windows/p127')
out.mkdir(parents=True,exist_ok=True)
assert not out.is_junction() and not out.is_symlink() and out.resolve().parent==Path('research/whp/windows').resolve()
for script in [base/'report.py',p/'gate.py']:
 subprocess.run([sys.executable,str(script),*sys.argv[1:]],check=True)
for group,items in {
 'p127':'package.py series.py whp.mjs state.py report.py mapper.py mapperchoice.py channels.py',
 'p128':'make.py go.cmd',
 'p129':'make.py check.py diag.mjs',
 'p130':'fixed.py',
 'p131':'make.py test.cmd diag.mjs',
 'p132':'make.py serial.py series.py whp.mjs gate.py archive.py',
}.items():
 dst=out/group
 dst.mkdir(exist_ok=True)
 for name in items.split():
  src=b/group/name
  (dst/name).write_text(src.read_text(encoding='utf-8'),encoding='utf-8',newline='\n')
def h(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def diff(a,b):
 return ''.join(difflib.unified_diff(a.read_text().splitlines(True),b.read_text().splitlines(True),str(a),str(b),n=2))
(out/'p128/run.patch').write_text(diff(b/'p124/run.inc',b/'p128/run.inc'),newline='\n')
for src in [base/'results.jsonl',base/'matrix.tsv',p/'split.json',p/'observed.json']:
 (out/src.name).write_text(src.read_text(),newline='\n')
files=[b/'p124/ntvdm.exe',b/'p128/ntvdm.exe',b/'p124/w9xfat.dll',b/'p131/w9xfat.dll',b/'p131/diag.dll',b/'p129/w9xfat.dll',b/'p132/addon/w9xlfn.dll',b/'p132/addon/w9xtimer.dll',b/'p132/addon/w9xtimer.386',Path('src/addon/win9x-drv/w9xfat/dll/w9xfat.c'),Path('test/addon/win9x-drv/w9xfat/dll/fat-addon-contract.c')]
(out/'identity.txt').write_text(''.join(h(src)+'  '+src.as_posix()+'\n' for src in files),newline='\n')
logs='before after native-unit native-files host64-files'
(out/'native-checks.txt').write_text('\n'.join(k+'\n'+(b/'p131'/(k+'.log')).read_text().strip()+'\n' for k in logs.split()),newline='\n')
br=[];
for line in (base/'results.jsonl').read_text().splitlines():
 r=json.loads(line);n=r['name'];f=base/(n+'.cpu')
 if not f.is_file():continue
 a=f.read_bytes()
 br.append('\t'.join(map(str,[n,r['whp'],r['ccpu'],a.count(b'divide at '),a.count(b'timer-only '),a.count(b'spin '),h(f)])))
(out/'cpu.tsv').write_text('name\twhp\tccpu\tdivide\ttimer_only\tspins\tsha256\n'+'\n'.join(br)+'\n',newline='\n')
