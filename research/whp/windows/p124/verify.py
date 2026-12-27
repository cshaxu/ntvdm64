from pathlib import Path
import struct
import ctypes as c,os,subprocess,shutil,secrets,time,sys
from ctypes import wintypes as w
k=c.WinDLL('kernel32',use_last_error=True)
k.CreateJobObjectW.restype=w.HANDLE
job=w.HANDLE(k.CreateJobObjectW(None,None))
limits=(c.c_byte*144)()
c.c_uint.from_buffer(limits,16).value=0x2000
if c.sizeof(c.c_void_p)!=8 or not job or not k.SetInformationJobObject(job,9,limits,144):raise c.WinError(c.get_last_error())
if not k.AssignProcessToJobObject(job,w.HANDLE(-1)):raise c.WinError(c.get_last_error())
k.SetErrorMode(3)
home=Path('O:/tmp/WHP4C4')
if home.exists() and (home.is_junction() or home.is_symlink() or not (home/'owner.txt').is_file() or (home/'owner.txt').read_text()!=str(Path.cwd())):raise SystemExit('foreign root')
home.mkdir(exist_ok=True)
(home/'owner.txt').write_text(str(Path.cwd()))
(home/'cpu.log').unlink(missing_ok=True)
os.environ['TEMP']=os.environ['TMP']=str(home)
d=home/'system32'
if d.is_junction() or d.is_symlink():raise SystemExit('foreign system32')
d.mkdir(parents=True,exist_ok=True)
(d/'boot.trace').unlink(missing_ok=True)
for f in Path('O:/WINNT/system32').iterdir():
 if f.is_file() and not f.is_symlink() and f.suffix.lower() not in ['.reg','.pif','.nt']:shutil.copyfile(f,d/f.name)
for f in Path('../../assets/release').iterdir():
 if f.is_file() and f.suffix.lower() in ['.com','.exe','.dll']:shutil.copyfile(f,d/f.name)
for name in ['config.nt','autoexec.nt']:
 b=(Path('O:/WINNT/system32')/name).read_bytes()
 (d/name).write_bytes(b.replace(b'O:\\winnt\\system32',str(d).encode('ascii')))
if '--base' in sys.argv or '--without-dosx' in sys.argv:(d/'AUTOEXEC.NT').write_bytes(b'@echo off\r\n' if '--base' in sys.argv else b''.join(line for line in (d/'AUTOEXEC.NT').read_bytes().splitlines(True) if b'\\dosx' not in line.lower()))
shutil.copyfile('NTVDMD.DLL',d/'NTVDMD.DLL')
shutil.copyfile('ntvdm.exe',d/'ntvdm.exe')
shutil.copyfile('run16.exe',d/'run16.exe')
engine='--cpu='+os.environ.pop('PROBE_ENGINE','whp')
id='--id='+str(1000000000+secrets.randbelow(900000000))
s=subprocess.STARTUPINFO()
s.dwFlags=1
s.wShowWindow=0
def run(args):
 with (home/'out.log').open('wb') as log:
  p=subprocess.Popen(args,cwd=d,stdout=log,stderr=log,creationflags=subprocess.CREATE_NEW_CONSOLE,startupinfo=s)
  rc=p.wait(12);print(args[2:],id,hex(rc))
 print((home/'out.log').read_bytes()[:250]);return rc
def invoke(*args):
 return run([str(d/'run16.exe'),engine,id,'--wait',*args])
(d/'whp.ok').unlink(missing_ok=True)
(d/'WHP42.COM').write_bytes(bytes.fromhex('b82a4ccd21'))
(d/'WHP.BAT').write_bytes(b'@echo off\r\necho WHPBOOT>WHP.OK\r\nWHP42.COM\r\nif errorlevel 42 echo CHILD42>>WHP.OK\r\n')
code=bytes.fromhex('0e1fba0e00b409cd21b8254ccd21')+b'MZ-DOS'+bytes([13,10,36])
header=struct.pack('<14H',0x5a4d,32+len(code),1,0,2,32,0xffff,2,512,0,0,0,28,0)
(d/'WHP37.EXE').write_bytes(header.ljust(32,bytes(1))+code)
def verify(args,expected,rc=0):
 result=invoke(*args)
 output=(home/'out.log').read_bytes()
 if result!=rc or expected not in output:raise RuntimeError((args,result,output))
verify(['command.com','/c','echo','WHPBOOT'],b'WHPBOOT')
verify(['command.com','/c','dir','WHP*.*'],b'WHP42')
import re
if not re.search(rb'WHP42 +COM +5\s',(home/'out.log').read_bytes()):raise RuntimeError('size')
verify(['command.com','/c','type','WHP.BAT'],(d/'WHP.BAT').read_bytes())
r=invoke('command.com','/c','WHP.BAT')
v=(d/'WHP.OK').read_bytes() if (d/'WHP.OK').exists() else None
print('batch',r,v)
q=invoke('WHP42.COM')
print('direct',q)
if r!=42 or v!=b'WHPBOOT\r\nCHILD42\r\n' or q!=42:raise SystemExit(1)
verify(['WHP37.EXE'],b'MZ-DOS\r\n',37)
if '--base' not in sys.argv and '--without-dosx' not in sys.argv:
 (d/'DPMICHK.COM').write_bytes(bytes.fromhex('b88716cd2f09c07505b8004ccd21b8014ccd21'))
 verify(['DPMICHK.COM'],b'',0)
 print('DPMI 1687h present')
 shutil.copyfile('dp.com',d/'DPMI16.COM')
 verify(['DPMI16.COM'],b'',54)
 print('DPMI16 PASS')
trace=(home/'cpu.log').read_text()
if engine == '--cpu=ccpu40':
    assert trace.count('engine ccpu') == (8 if '--default' in sys.argv else 6) and 'engine whp' not in trace,trace[-250:]
    assert not any(x in trace for x in ['stop ','failure ','AV ']),trace[-250:]
else:
    assert trace.count('1 exit ' )>=6 and not any(x in trace for x in ['stop ','failure ','AV ']),trace[-250:]
    if '--default' in sys.argv:assert 'protected mode' in trace
Path(sys.argv[1][2:]+'.trace').write_text(trace)
print('PASS')
