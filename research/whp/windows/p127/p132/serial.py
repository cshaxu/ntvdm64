from pathlib import Path
f=Path('build/p132/series.py')
s=f.read_text()
idx=s.index('obs=Path(')
s=s[:idx]+'''# Single-owner continuation. Lock the existing trace ownership record for
# this invocation. A second batch cannot claim it, even in between boots.
import msvcrt
lease=(trace/'owner.txt').open('r+b')
msvcrt.locking(lease.fileno(),msvcrt.LK_NBLCK,1)
def idle():
 if (trace/'cpu.log').exists():raise RuntimeError('CPU trace is in use')
 for slot in ('w95c7','w98c7','wmec7','d','e','f'):
  if os.path.lexists(Path('O:/tmp/n64')/slot):raise RuntimeError('occupied slot: '+slot)
idle()
history=[json.loads(r) for r in (root/'results.jsonl').read_text().splitlines()]
if not history or history[-1]['exit'] or history[-1]['whp']!=1 or history[-1]['ccpu']:raise RuntimeError('Previous batch not cleanly completed')
print('Exclusive lease. Last completed case:',history[-1]['name'],flush=True)
''' + s[idx:]
s=s.replace(" name,case,v=arg.split(':')"," idle()\n name,case,v=arg.split(':')\n if any(item['name']==name for item in history):raise RuntimeError('Duplicate run id')")
s+="\nidle()\nlease.seek(0)\nmsvcrt.locking(lease.fileno(),msvcrt.LK_UNLCK,1)\nlease.close()\n"
f.write_text(s)
