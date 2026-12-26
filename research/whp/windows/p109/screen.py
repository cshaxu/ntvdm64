from pathlib import Path
exec(Path("verify.py").read_text().split("(d/'whp.ok')")[0])
import re
ver=sys.argv[1]
assert ver in ['101','203','30','31']
early=len(ver)==3
src=Path('O:/W'+ver)
mode=sys.argv[2] if not early else ''
dst=home/('X'+ver+mode)
if not dst.exists():
 if any(f.is_symlink() or f.is_junction() for f in src.rglob('*')):raise RuntimeError('link')
 shutil.copytree(src,dst)
 for f in dst.rglob('*'):
  if f.is_file() and f.suffix.lower() in ['.ini','.nt','.cfg','.bat']:
   data=f.read_bytes()
   new=re.sub(re.escape(str(src).encode())+rb'(?=\\|\s|;|$)',lambda _:str(dst).encode(),data,flags=re.I)
   if new!=data:f.write_bytes(new)
patch=dst/'PATCH'
(patch/'TEMP').mkdir(exist_ok=True)
for name in ['AUTOEXEC.NT','CONFIG.NT']:shutil.copyfile(patch/name,d/name)
b=bytearray(Path('early.exe' if early else 'w30.exe' if ver=='30' else 'witness.exe').read_bytes())
for var in ['BOOT','READY']:
 target=dst/('W31'+var+'.BIN')
 target.unlink(missing_ok=True)
 i=b.index(('@W31_'+var+'_PATH@').encode())
 b[i:i+128]=str(target).encode().ljust(128,b'\0')
if not early:(dst/'WITNESS.EXE').write_bytes(b)
ini=dst/'WIN.INI'
ini.write_bytes(re.sub(rb'(?im)^run=[^\r\n]*',lambda _:(b'run=PEHOOK16.EXE' if early else b'run=WITNESS.EXE'),ini.read_bytes()))
done=dst/'DONE.TXT'
done.unlink(missing_ok=True)
(dst/'LAUNCH.BAT').write_bytes(b'@echo off\r\nWIN.COM '+('/'+mode if mode else 'MSDOS.EXE' if ver=='203' else '').encode()+b'\r\nif errorlevel 1 echo FAIL>ERR.TXT\r\nSCREEN.COM\r\necho BACK>DOne.txt\r\n')

for old in [dst/'SCREEN.BIN',dst/'ERR.TXT']:
 old.unlink(missing_ok=True)
shutil.copyfile('screen.com',dst/'SCREEN.COM')
pif=patch/'WHP.PIF'
pif.unlink(missing_ok=True)
subprocess.run([patch/'PIF.EXE','create',pif,'--title','WHP31','--program',d/'COMMAND.COM','--directory',dst,'--arguments','/c LAUNCH.BAT','--config',patch/'CONFIG.NT','--autoexec',patch/'AUTOEXEC.NT','--close-on-exit',*([] if early else ['--w386-max-xms','65535','--w386-flags','0x1003','--nt31-flags','1'])],cwd=dst,check=True)
(home/'whp-screen.bin').unlink(missing_ok=True)
os.environ['PATH']=str(dst)+';'+str(dst/'SYSTEM')+';'+str(d)
env={n:os.environ[n] for n in ('SystemRoot','WINDIR','COMSPEC','TEMP','TMP') if n in os.environ}
env['PATH']=str(d)+';'+env['SystemRoot']+r'\system32'
p=subprocess.Popen([str(d/'run16.exe'),engine,id,'--wait',str(pif)],cwd=dst,env=env,creationflags=subprocess.CREATE_NEW_CONSOLE,startupinfo=s)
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
phase=0
def respond(pid,ntcon):
 global phase
 for hwnd in windows(pid):
  h=w.HWND(hwnd)
  if ntcon:
   b=c.create_unicode_buffer(100)
   u.GetClassNameW(h,b,100)
   if b.value!='LibKvmWindow':continue
   if early:
    if phase==0:
     if time.monotonic()-start<5:return
     data=Path(ver+'desk.bmp').read_bytes()
     if sum(min(pixel)>=240 for pixel in zip(data[54::64],data[55::64],data[56::64]))<4000:return
    def key(code,down):
     scan=u.MapVirtualKeyW(code,0)
     u.PostMessageW(h,256 if down else 257,code,(scan<<16)|1|(0 if down else 0xc0000000))
    def tap(code):key(code,True);key(code,False)
    if phase in [0,2,4,6,8,10]:shutil.copyfile(ver+'desk.bmp',ver+'-'+str(phase)+'.bmp')
    if phase==0:key(18,True);tap(83);key(18,False)
    if phase==2 and ver=='101':tap(40)
    if phase in [4,6]:tap(13)
    phase+=1
    return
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
def frame():return Path(ver+mode+'desk.bmp').read_bytes()

def capture():
 ids=(c.c_uint64*128)()
 if not k.QueryInformationJobObject(job,3,ids,c.sizeof(ids),None):return
 for pid in ids[1:1+(ids[0]>>32)]:
  h=k.OpenProcess(4096,0,pid)
  if not h:continue
  path=c.create_unicode_buffer(1024);n=c.c_ulong(1024)
  k.QueryFullProcessImageNameW(h,0,path,c.byref(n));k.CloseHandle(h)
  if path.value.lower()==str(d/'ntvdm.exe').lower():respond(pid,False)
  if path.value.lower()==str(d/'ntcon.exe').lower():
   out=Path(ver+mode+'desk.bmp')
   tmp=Path('snap.bmp');tmp.unlink(missing_ok=True)
   r=subprocess.run([str(Path('surface.exe').resolve()),str(pid),'Default',str(tmp)],stdout=-1)
   if r.returncode==0:shutil.copyfile(tmp,out);respond(pid,True)
start=time.monotonic()
end=time.monotonic()+int(os.getenv('LIMIT','30'))
while p.poll() is None and time.monotonic()<end:
 time.sleep(.65)
 capture()
rc=p.poll() if p.poll() is not None else 'timeout'
print(ver,mode,rc,done.exists(),'boot',(dst/'W31BOOT.BIN').exists(),'ready',target.read_bytes() if target.exists() else 'none')
screen=dst/'SCREEN.BIN'
if screen.exists():
 data=screen.read_bytes()[::2].replace(b'\0',b' ')
 for i in range(0,len(data),80):
  if data[i:i+80].strip():print(ascii(data[i:i+80].rstrip()))
if early:raise SystemExit(0 if done.exists() and done.read_bytes().strip()==b'BACK' and rc==0 and phase>=7 else 1)
raise SystemExit(0 if done.exists() and rc==0 and target.exists() and target.read_bytes()[:4]==b'W31C' and len(target.read_bytes())==10 and any(target.read_bytes()[8:]) else 1)
