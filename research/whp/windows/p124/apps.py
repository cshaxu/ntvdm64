"""Isolated guest Notepad + key-down / release gate. Reuses the Win16 witness."""
from pathlib import Path
import os,sys,subprocess,shutil,time
home=Path('O:/tmp/WHP4C4')
def guest(ver):
 w9=ver in ['95','98','ME']
 image=r'C:\WINDOWS' if w9 else str(home/('P'+ver))
 src=Path('../../test/integration/observation/win31_startup_contract.asm').read_text()
 i=src.index('; Center the pointer')
 j=src.index('push word [app_window-data]\npush word 0x10',i)
 src=src[:i]+'''mov bx,mouse_ready-data
call .announce
.down:
api 1,29
push word 16
api 2,249
test ax,0x8000
jz .down
mov bx,mouse_down-data
call .announce
.up:
api 1,29
push word 16
api 2,249
test ax,0x8000
jnz .up
'''+src[j:]
 Path('application.asm').write_text(("%define W31_EXPECTED_VERSION 0x0300\n" if ver.startswith('30') else '')+"%define W31_MOUSE_ONLY 1\n%define W31_PROMPT_CHECK 1\n%define W31_INSTALL '"+image+"'\n"+src)
 subprocess.run(['nasm','-f','bin','application.asm','-o','application.exe'],check=True)
 target=Path('w9.py' if w9 else 'direct-win.py').read_text()
 target=target.replace("Path('witness.exe')","Path('application.exe')").replace("Path('early.exe' if early else 'w30.exe' if ver=='30' else 'witness.exe')","Path('application.exe')")
 target=target.replace("def respond(pid,ntcon):","action=0\nfor marker in ['MREADY.BIN','MDOWN.BIN']:(patch/marker).unlink(missing_ok=True)\ndef respond(pid,ntcon):\n global action")
 line="   if b.value!='LibKvmWindow':continue"
 target=target.replace(line,line+'''
   if action<2 and (patch/['MREADY.BIN','MDOWN.BIN'][action]).exists():
    print("key",action,"in",ver,flush=True)
    shutil.copyfile(ver+mode+('' if ver in ['95','98','ME'] else 'desk')+'.bmp','app-'+ver+mode+'-'+str(action)+'.bmp')
    assert u.PostMessageW(h,256+action,16,0x2a0001 if action==0 else 0xc02a0001)
    action+=1
''')
 target=target.replace("rc==0 and","action==2 and rc==0 and").replace("if (dst/'W31BOOT.BIN').exists() and rc==0","if action==2 and (dst/'W31BOOT.BIN').exists() and rc==0")
 sys.argv=[sys.argv[0],ver] if w9 else [sys.argv[0],ver[:2],ver[-1]]
 exec(target,globals())
if sys.argv[1]=='guest':
 guest(sys.argv[2])
else:
 for ver in sys.argv[1:]:
  w9=ver in ['95','98','ME']
  start=time.perf_counter()
  result=subprocess.run([sys.executable,__file__,'guest',ver],env={**os.environ,'LIMIT':'105','PROBE_ENGINE':'whp'},stdout=-1,stderr=-2)
  Path('app-'+ver+'.out').write_bytes(result.stdout)
  print(ver,result.returncode,round(time.perf_counter()-start,2),result.stdout[-235:],flush=True)
  assert home.resolve()==home and not home.is_junction() and (home/'owner.txt').read_text()==str(Path.cwd())
  if (home/'cpu.log').exists():shutil.copyfile(home/'cpu.log','app-'+ver+'.trace')
  if w9:
   root=home/('W'+ver+'C')
   tail=Path('nine.py').read_text()
   exec(tail[tail.index(" (home/'ntvdm64.ini')"):tail.index('raise SystemExit')].replace('\n ','\n').lstrip())
  if result.returncode or b'key 1 in' not in result.stdout or b"ready b'W31C" not in result.stdout or b'boot True' not in result.stdout or b'Sound Blaster warning' in result.stdout:sys.exit(1)
