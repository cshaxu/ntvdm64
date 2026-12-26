from pathlib import Path
import subprocess,concurrent.futures
repo=Path('../..').resolve()
d=Path('pass7').resolve()
d.mkdir(exist_ok=True)
groups=['softpc.new/host/src','softpc.new/base/system','softpc.new/obj.vdm','dbg','oemuni']
def build(group):
 root=Path('xp64')/group
 args=(root/'group.rsp').read_text().splitlines()
 flags=args[0].replace('/Od','/O2')
 flags='/I'+str(Path('pass6').resolve())+' '+flags+' /FI'+str(Path('pass6/defs.h').resolve())
 files=[]
 for item in map(Path,args[1:]):
  if (root/(item.stem+'.obj')).exists():continue
  current=repo/'src/mvdm-host'/group/item.name
  files.append(str(current if current.exists() and group in ('softpc.new/obj.vdm','oemuni','dbg') else item))
 if not files:return
 o=d/group
 o.mkdir(exist_ok=True,parents=True)
 (o/'group.rsp').write_text('\n'.join([flags]+files))
 with (o/'cl.log').open('w') as f:subprocess.run(['cl','@group.rsp'],cwd=o,stdout=f,stderr=subprocess.STDOUT)
with concurrent.futures.ThreadPoolExecutor(2) as pool:list(pool.map(build,groups))
