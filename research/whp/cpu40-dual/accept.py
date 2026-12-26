from pathlib import Path
import hashlib,subprocess,sys,os
root=Path('O:/tmp/WHP40Z')
def digest(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
image=digest('ntvdm.exe')
for tag,engine,args in [
 ('soft','ccpu40',['irq.py']),('timer','whp',['irq.py']),
 ('key','whp',['interactive.py','input']),('editor','whp',['interactive.py','edit']),
 ('standard','whp',['w31.py','S']),('enhanced','whp',['w31.py','3'])]:
 env=dict(os.environ,PROBE_ENGINE=engine)
 env.pop('WHP_EXPERIMENT_CPU',None)
 r=subprocess.run([sys.executable,*args],env=env,stdout=subprocess.PIPE,stderr=-2)
 trace=(root/'cpu.log').read_text()
 Path(tag+'.trace').write_text(trace)
 Path(tag+'.log').write_bytes(r.stdout)
 assert digest(root/'system32/ntvdm.exe')==image
 print(tag,image[:12],r.returncode,r.stdout[-135:],trace[-165:],flush=True)
 assert ('engine whp' if engine=='whp' else 'engine ccpu') in trace
 if tag in ['standard','enhanced']:
  f=root/('W31'+args[1])/'W31READY.BIN'
  print('desktop',f.read_bytes() if f.exists() else 'not established',flush=True)
 else:
  assert not r.returncode
  if engine=='whp':assert '1 exit ' in trace and 'irq vec=8' in trace
  if tag in ['key','editor']:assert 'irq vec=9' in trace and 'irq vec=71' in trace
