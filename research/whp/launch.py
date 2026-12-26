from pathlib import Path
import ctypes as c,os,subprocess,shutil,secrets,time,sys
from ctypes import wintypes as w
k=c.WinDLL('kernel32',use_last_error=True)
k.CreateJobObjectW.restype=w.HANDLE
job=w.HANDLE(k.CreateJobObjectW(None,None))
limits=(c.c_byte*144)()
c.c_uint.from_buffer(limits,16).value=0x2000
assert c.sizeof(c.c_void_p)==8 and job and k.SetInformationJobObject(job,9,limits,144),c.get_last_error()
assert k.AssignProcessToJobObject(job,w.HANDLE(-1)),c.get_last_error()
k.SetErrorMode(3)
home=Path('O:/tmp/WHP64A')
if home.exists() and (home.is_junction() or home.is_symlink() or not (home/'owner.txt').is_file() or (home/'owner.txt').read_text()!=str(Path.cwd())):raise SystemExit('foreign root')
home.mkdir(exist_ok=True)
(home/'owner.txt').write_text(str(Path.cwd()))
os.environ['TEMP']=os.environ['TMP']=str(home)
d=home/'system32'
d.mkdir(parents=True,exist_ok=True)
(d/'boot.trace').unlink(missing_ok=True)
for f in Path('O:/WINNT/system32').iterdir():
 if f.is_file() and not f.is_symlink() and f.suffix.lower() not in ['.reg','.pif','.nt']:shutil.copyfile(f,d/f.name)
for f in Path('../../assets/release').iterdir():
 if f.is_file() and f.suffix.lower() in ['.com','.exe','.dll']:shutil.copyfile(f,d/f.name)
for name in ['config.nt','autoexec.nt']:
 b=(Path('O:/WINNT/system32')/name).read_bytes()
 (d/name).write_bytes(b.replace(b'O:\\winnt\\system32',str(d).encode('ascii')))
shutil.copyfile('pass18/NTVDMD.DLL',d/'NTVDMD.DLL')
shutil.copyfile('linktest/trace.exe',d/'ntvdm.exe')
id='--id='+str(1000000000+secrets.randbelow(900000000))
s=subprocess.STARTUPINFO()
s.dwFlags=1
s.wShowWindow=0
def run(args):
 with (home/'out.log').open('wb') as log:
  p=subprocess.Popen(args,cwd=d,stdout=log,stderr=log,creationflags=subprocess.CREATE_NEW_CONSOLE,startupinfo=s)
  try:print(args[0],id,hex(p.wait(12)))
  except subprocess.TimeoutExpired:print('timeout',p.pid)
 print((home/'out.log').read_bytes()[:250])
run([str(d/'ntvdm.exe'),'--id=invalid'])
run([str(d/'run16.exe'),id,'--wait','command.com','/c','echo','WHPBOOT'])

if (d/'boot.trace').exists():print((d/'boot.trace').read_text()[-350:])
