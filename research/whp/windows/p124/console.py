from pathlib import Path
exec(Path("verify.py").read_text().split("(d/'whp.ok')")[0])
for name in ['EDIT.COM','EDIT.HLP','QBASIC.EXE','QBASIC.HLP']:
 shutil.copyfile(Path('O:/WINNT')/name,d/name)
mode=sys.argv[1]
subprocess.run(['yasm','-f','bin','tty.asm' if mode=='tty' else 'input.asm','-o',str(d/'input.com')],check=True)
args=['INPUT.COM'] if mode in ['input','tty'] else ['EDIT.COM','SAVED.TXT']
(d/'SAVED.TXT').unlink(missing_ok=True)
sys.stdout=open('console-'+mode+'.log','w',buffering=1)
sys.stderr=sys.stdout

p=subprocess.Popen([str(d/'run16.exe'),engine,id,'--wait',*args],cwd=d)
def handle(name):
 h=k.CreateFileW(name,0xc0000000,3,None,3,0,None)
 if h==-1:raise c.WinError(c.get_last_error())
 return h
hin=handle('CONIN$')

def read():
 h=handle('CONOUT$')
 try:
  a=(c.c_short*11)()
  if not k.GetConsoleScreenBufferInfo(h,a):return ''
  n=c.c_ulong()
  size=a[0]*(a[8]-a[6]+1)
  b=c.create_unicode_buffer(size+1)
  if not k.ReadConsoleOutputCharacterW(h,b,size,a[6]<<16,c.byref(n)):return ''
  return b[:n.value].replace(chr(0),' ').rstrip()
 finally:k.CloseHandle(h)
def send(data):
 n=c.c_ulong()
 if not k.WriteConsoleInputW(hin,data,len(data)//20,c.byref(n)) or n.value!=len(data)//20:raise c.WinError(c.get_last_error())
def key(v,ch=0):
 scan=c.windll.user32.MapVirtualKeyW(v,0)
 send(b''.join(struct.pack('<IIHHHHI',1,down,1,v,scan,ch,0) for down in [1,0]))
def mouse(x,y,buttons,flag=0):
 send(struct.pack('<IhhIII',2,x,y,buttons,0,flag))

def wait(marker):
 end=time.monotonic()+8
 while p.poll() is None and time.monotonic()<end:
  if marker in read():
   print('seen',marker);return
  time.sleep(.04)
 raise RuntimeError((marker,p.poll(),str(read().encode("ascii","replace").decode().replace("?","").split())))
def file_menu():
 mouse(2,0,0,1);mouse(2,0,1);mouse(2,0,0)
 wait('Save As')
if mode in ['input','tty']:
 wait('PRESSKEY')
 key(75,107)
 wait('MOUSEWAIT')
 time.sleep(.55) # NT's mode switch intentionally suppresses early mouse events.
 mouse(10,5,0,1);mouse(10,5,1)
 expected=39
else:
 wait('SAVED.TXT')
 wait('Help')
 wait('00001:001')
 if engine=='--cpu=ccpu40':
  assert 'engine ccpu' in (home/'cpu.log').read_text()
 else:
  end=time.monotonic()+8
  while time.monotonic()<end:
   if 'vp ' in (home/'cpu.log').read_text().split('protected mode')[-1]:break
   time.sleep(.04)
  else:raise RuntimeError('no post-init VP sample')

 for i,ch in enumerate('whptest'):
  key(ord(ch.upper()),ord(ch));wait('whptest'[:i+1])
 wait('whptest')
 file_menu()
 key(83,115)
 wait('whptest')
 saved=(d/'SAVED.TXT').read_bytes()
 print('saved',saved)
 if saved!=b'whptest\r\n':raise RuntimeError('bad content')
 file_menu()
 key(88,120)
 expected=0
rc=p.wait(10)
print('exit',rc)
if rc!=expected:raise RuntimeError(rc)
