from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import subprocess
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm')
repo=Path('../..').resolve()
def gen(d):
 data=(Path('xp64')/d/'group.rsp').read_text().splitlines()
 flags=data[0].replace('/I "'+str(xp.as_posix())+'/softpc.new/base/inc"','')
 flags+=' /I'+str(xp/'softpc.new/base/inc')
 if d=='dos/dem':flags+=' /DWIN_32 /DDEVL'
 if d.startswith('dos'):flags='/I'+str(repo/'src/mvdm-host/inc')+' '+flags
 if d=='dpmi32':flags+=' /DLINKED_INTO_MONITOR /FI'+str((Path.cwd()/'dpmi_profile.h'))
 sources=[Path(f) for f in data[1:]]
 if d.startswith('dos'):
  sources=[repo/'src/mvdm-host'/f.relative_to(xp) for f in sources]
 if d=='dpmi32':
  sources=[f for f in sources if f.name!='dpmimemr.c']+list((xp/'dpmi32/i386').glob('*.c'))
 root=Path('pass3')/d
 root.mkdir(exist_ok=True,parents=True)
 (root/'group.rsp').write_text('\n'.join([flags]+list(map(str,sources))))
 with (root/'cl.log').open('w') as log:subprocess.run(['cl','@group.rsp'],cwd=root,stdout=log,stderr=subprocess.STDOUT)
with ThreadPoolExecutor(2) as pool:list(pool.map(gen,['dos/command','dos/dem','dpmi32']))
