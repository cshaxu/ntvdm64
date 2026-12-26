from pathlib import Path
import re,stat,string
exec(Path('verify.py').read_text().split("(d/'whp.ok')")[0])
ver=sys.argv[1]
assert ver in ['95','98','ME']
src=Path('O:/W'+ver+'C')
root=home/src.name
if not root.exists():
 assert not any(f.is_symlink() or f.is_junction() for f in src.rglob('*'))
 need=sum(f.stat().st_size for f in src.rglob('*') if f.is_file())
 assert shutil.disk_usage(home).free-need>275*1024**3
 shutil.copytree(src,root)
dst=root/'WINDOWS'
patch=dst/'PATCH'
(patch/'TEMP').mkdir(exist_ok=True)
for n in ['w9xfat','w9xlfn','w9xtimer']:
 f=patch/(n+'.dll')
 f.chmod(stat.S_IWRITE)
 shutil.copyfile(n+'.dll',f)
for n in ['CONFIG.NT','AUTOEXEC.NT']:shutil.copyfile(patch/n,d/n)
b=bytearray(Path('witness.exe').read_bytes())
for var in ['BOOT','READY']:
 f=root/('W31'+var+'.BIN');f.unlink(missing_ok=True)
 i=b.index(('@W31_'+var+'_PATH@').encode())
 b[i:i+128]=('C:\\'+f.name).encode().ljust(128,b'\0')
(root/'WITNESS.EXE').write_bytes(b)
bat=patch/'STARTWIN.BAT'
bat.chmod(stat.S_IWRITE)
bat.write_bytes(bat.read_bytes().replace(b'WIN.COM\r',b'WIN.COM /B\r'))
for log in [root/'BOOTLOG.TXT',dst/'BOOTLOG.TXT']:
 if log.exists():
  log.chmod(stat.S_IWRITE);log.unlink()
ini=dst/'WIN.INI'
ini.chmod(stat.S_IWRITE)
txt,n=re.subn(rb'(?im)^run=[^\r\n]*',lambda _:b'run=C:\\WITNESS.EXE',ini.read_bytes());assert n==1
ini.write_bytes(txt)
empty=home/'EMPTY';empty.mkdir(exist_ok=True)
virtual=home/'VROOT'
clone=virtual/str(home)[3:]
clone.mkdir(exist_ok=True,parents=True)
shutil.copytree(d,clone/'system32',dirs_exist_ok=True)
lines=['[Drives]']+[letter+'='+str(root if letter=='C' else virtual if letter=='O' else empty) for letter in string.ascii_uppercase]
(home/'ntvdm64.ini').write_text('\n'.join(lines)+'\n',encoding='ascii')
pif=home/'VBOOT.PIF';pif.unlink(missing_ok=True)
subprocess.run([patch/'PIF.EXE','create',pif,'--title','Windows','--program',r'C:\WINDOWS\COMMAND.COM','--directory',r'C:\WINDOWS','--arguments',r'/c C:\WINDOWS\PATCH\STARTWIN.BAT','--config',d/'CONFIG.NT','--autoexec',d/'AUTOEXEC.NT','--close-on-exit','--w386-max-xms','49152','--w386-flags','0x1003','--nt31-flags','1'],check=True)
env={n:os.environ[n] for n in ('SystemRoot','WINDIR','COMSPEC','TEMP','TMP') if n in os.environ}
env['PATH']=str(d)+';'+env['SystemRoot']+r'\system32'
p=subprocess.Popen([str(d/'run16.exe'),engine,id,'--wait',str(pif)],cwd=dst,env=env,creationflags=subprocess.CREATE_NEW_CONSOLE,startupinfo=s)
mode=''
u=c.WinDLL('user32')
import hashlib
def windows(pid):
 found=[]
 @c.WINFUNCTYPE(c.c_int,w.HWND,w.LPARAM)
 def cb(hwnd,z):
  v=c.c_ulong()
  u.GetWindowThreadProcessId(w.HWND(hwnd),c.byref(v))
  if pid==v.value:found.append(hwnd)
  return 1
 u.EnumWindows(cb,0)
 return found
def respond(pid,ntcon):
 for hwnd in windows(pid):
  h=w.HWND(hwnd)
  if ntcon:
   b=c.create_unicode_buffer(100)
   u.GetClassNameW(h,b,100)
   if b.value!='LibKvmWindow':continue
   if Path('sound.bmp').exists() and frame()==Path('sound.bmp').read_bytes():
    print('Sound Blaster warning, OK',flush=True)
    u.PostMessageW(h,256,13,0x1c0001);u.PostMessageW(h,257,13,0xc01c0001)
  else:
   def text(i):
    b=c.create_unicode_buffer(512)
    child=u.GetDlgItem(h,i)
    if child:u.SendMessageTimeoutW(child,13,len(b),b,2,300,None)
    return b.value
   if u.GetDlgItem(h,104):
    m=text(104)
    print('dialog',m,flush=True)
    if text(102)=='&Ignore' and re.search(r'The system cannot open COM[1-4] port requested by the application\.',m):u.PostMessageW(u.GetDlgItem(h,102),245,0,0)
def frame():return Path(ver+mode+'.bmp').read_bytes()

workers={}
def capture():
 ids=(c.c_uint64*128)()
 if not k.QueryInformationJobObject(job,3,ids,c.sizeof(ids),None):return
 for pid in ids[1:1+(ids[0]>>32)]:
  h=k.OpenProcess(4096,0,pid)
  if not h:continue
  path=c.create_unicode_buffer(1024);n=c.c_ulong(1024)
  k.QueryFullProcessImageNameW(h,0,path,c.byref(n));k.CloseHandle(h)
  if path.value.lower()==str(d/'ntvdm.exe').lower():
   if pid not in workers:workers[pid]=k.OpenProcess(4096,0,pid)
   respond(pid,False)
  if path.value.lower()==str(d/'ntcon.exe').lower():
   out=Path(ver+mode+'.bmp')
   tmp=Path('snap.bmp');tmp.unlink(missing_ok=True)
   r=subprocess.run([str(Path('surface.exe').resolve()),str(pid),'Default',str(tmp)],stdout=-1)
   if r.returncode==0:tmp.replace(out);respond(pid,True)
end=time.monotonic()+int(os.getenv('LIMIT','155'))
while p.poll() is None and time.monotonic()<end:
 time.sleep(.8)
 capture()
for pid,h in workers.items():
 code=w.DWORD()
 if k.GetExitCodeProcess(h,c.byref(code)):print("worker",pid,hex(code.value))
 k.CloseHandle(h)
rc=p.poll() if p.poll() is not None else 'timeout'
for log in [root/'BOOTLOG.TXT',dst/'IOS.LOG',dst/'BOOTLOG.TXT']:
 if log.exists():shutil.copyfile(log,ver+'-'+log.name)
print(ver,rc,'boot',(root/'W31BOOT.BIN').exists(),'ready',f.read_bytes() if f.exists() else 'none')
raise SystemExit(0 if rc==0 and f.exists() and len(f.read_bytes())==10 and any(f.read_bytes()[8:]) else 1)
