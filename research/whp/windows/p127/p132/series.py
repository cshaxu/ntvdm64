from pathlib import Path
import subprocess,sys,os,time,shutil,json
root=Path('build/p127').resolve()
trace=Path('O:/tmp/WHP4C4')
assert (trace/'owner.txt').read_text()==str(root) and not trace.is_junction()
# Single-owner continuation. Lock the existing trace ownership record for
# this invocation. A second batch cannot claim it, even in between boots.
import msvcrt
lease=(trace/'owner.txt').open('r+b')
msvcrt.locking(lease.fileno(),msvcrt.LK_NBLCK,1)
def idle():
 if (trace/'cpu.log').exists():raise RuntimeError('CPU trace is in use')
 for slot in ('w95c7','w98c7','wmec7','d','e','f'):
  if os.path.lexists(Path('O:/tmp/n64')/slot):raise RuntimeError('occupied slot: '+slot)
idle()
single='--single-package' in sys.argv
if single:sys.argv.remove('--single-package')
logfile=root/'results.jsonl'
history=[json.loads(r) for r in logfile.read_text().splitlines()] if logfile.is_file() else []
if history or not single:
 if not history or history[-1]['exit'] or history[-1]['whp']!=1 or history[-1]['ccpu']:raise RuntimeError('Previous batch not cleanly completed')
 print('Exclusive lease. Last completed case:',history[-1]['name'],flush=True)
obs=Path('build/.ninja/fixtures-x64/console-startup-observer.exe').resolve()
for arg in sys.argv[1:]:
 idle()
 name,case,v=arg.split(':')
 if any(item['name']==name for item in history):raise RuntimeError('Duplicate run id')
 src=Path('O:/W'+v+'C')
 win=src/'WINDOWS'
 assert v in ('95','98','ME') and name.isalnum()
 out=root/name
 assert not out.exists() and not (root/(name+'.log')).exists()
 assert shutil.disk_usage(root).free-sum(f.stat().st_size for f in src.rglob('*') if f.is_file())-100*1024**2>275*1024**3
 args=['--package-root',Path('build/p132').resolve()/('tracepkg' if case=='diagfat' and not single else 'pkg'),'--output-root',out]
 if case=='start':
  runner='verify-startup-audio'
  args+=['--observer',obs,'--install-root',src]
 elif case in ('api','timed-api','path','path-long'):
  runner='lfncmp95/verify-win9x-api'
  args+=['--installed-root',src,'--lfn-addon-root',Path("build/p132").resolve()/'addon','--witness',case,'--cpu-profile','whp']
 else:
  args+=['--observer',obs,'--install-source',win]
  if case=='desk':
   runner='verify-guest-desktop-startup'
   args+=['--case','win95','--dos-fullscreen-roundtrip','1']
  elif case in ('wav','midi','both','combo','mpu','port'):
   runner='verify-guest-windows-audio'
   args+=['--version','95','--kind','both' if case in ('combo','mpu','port') else case]
   if case in ('combo','mpu','port'):args+=['--fullscreen-roundtrip','1']
   if case=='port':args+=['--midi-port','0']
  elif case in ('fat','diagfat'):
   runner='private-drives/run-win95'
   args+=['--w9xfat','1']
  elif case in ('mouse','mouse0'):
   runner='observation/verify-w9x-mouse'
   args+=['--mouse-driver',Path("build/p132").resolve()/'addon/MOUSE.DRV','--multitask','0' if case=='mouse0' else '1']
  elif case in ('sched','dos','native','restart'):
   runner='multitask/verify-win95-launch-matrix'
   if case!='sched':args+=['--'+dict(dos='dos-reentry',native='native-scheduling',restart='restart-check')[case],'1']
  elif case in ('edit','guestedit','blockedit'):
   runner='ntvdm64-386/verify-win95-editors'
   args+=['--driver-image',Path("build/p132").resolve()/'addon/mltitask.386','--instance-driver',Path("build/p132").resolve()/'addon/insignia.386','--guest-user-input','--save-witness','--read-write-witness','--frontend-mouse-probe-root',Path('build/.ninja/fixtures-x64/mouse-tools').resolve(),'--frontend-keyboard','--fullscreen-transitions','--dos-only','1' if case=='guestedit' else '0','--multitask','0' if case=='blockedit' else '1']
  else:raise ValueError(case)
 os.environ['WHP_AUDIO_PROFILE']='mpu' if case=='mpu' else 'original'
 os.environ['WHP_SHUTDOWN_TRACE']='1' if case=='diagfat' else '0'
 logfile=trace/'cpu.log'
 assert not logfile.exists()
 t=time.monotonic()
 print('start',name,flush=True)
 with (root/(name+'.log')).open('xb') as log:
  code=subprocess.call(['node','--import','./build/p132/whp.mjs','test/integration/'+runner+'.mjs',*args],stdout=log,stderr=subprocess.STDOUT)
 sec=round(time.monotonic()-t,2)
 raw=logfile.read_bytes() if logfile.exists() else b''
 if raw:logfile.replace(root/(name+'.cpu'))
 row=dict(name=name,case=case,os=v,exit=code,sec=sec,whp=raw.count(b'engine whp'),ccpu=raw.count(b'engine ccpu'))
 print(row,flush=True)
 with (root/'results.jsonl').open('a') as r:print(json.dumps(row),file=r)
 if not row['whp'] or row['ccpu']:break

idle()
lease.seek(0)
msvcrt.locking(lease.fileno(),msvcrt.LK_UNLCK,1)
lease.close()
