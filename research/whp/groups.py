from pathlib import Path
from collections import defaultdict
import subprocess,re,sys
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm')
base=xp/'softpc.new'
dirs=defaultdict(set)
for l in Path('whole.log').read_text().splitlines():
 p=Path(l.split(' -c ')[-1]) if 'cl.exe"' in l else None
 if not p or 'mvdm-host' not in p.parts:continue
 f=xp/p.relative_to(*p.parts[:p.parts.index('mvdm-host')+1])
 if not f.exists() or any(k in f.parts for k in ('ccpu386','cvidc')):continue
 dirs[f.parent].add(f)
for f in (xp/'v86/monitor/i386').glob('*.c'):
 if f.name!='proflib.c':dirs[f.parent].add(f)
root=Path.cwd()
flags=Path('bios.rsp').read_text().replace('/DCPU_30_STYLE','').replace('/DV7VGA','/DC_VID /DX86GFX /DARCX86').replace('/DNTVDM ','').replace('/W4','/W2').replace('/O2','/Od')
for d,files in dirs.items():
 target=root/'xp64'/d.relative_to(xp)
 target.mkdir(parents=True,exist_ok=True)
 rsp=target/'group.rsp'
 rsp.write_text(flags+' /I'+str(d)+'\n'+'\n'.join(str(f) for f in sorted(files)))
 print(d,len(files),flush=True)
 with (target/'cl.log').open('w') as log:
  subprocess.run(['cl','@group.rsp'],cwd=target,stdout=log,stderr=subprocess.STDOUT)
