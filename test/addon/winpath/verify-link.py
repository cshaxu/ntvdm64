import pathlib,subprocess,sys
bin=pathlib.Path(sys.argv[1]).resolve(); out=pathlib.Path(sys.argv[2]).resolve();out.mkdir(parents=True,exist_ok=False)
lnk=bin/'lnk.exe';tool=bin/'winpath.exe'; f=out/'TEST.LNK'
def call(*args):
 p=subprocess.run([str(args[0]),*map(str,args[1:])],capture_output=True);assert p.returncode==0,(args,p.stdout,p.stderr);return p.stdout.decode('utf-8')
call(lnk,'create',f,'--target',r'C:\OTHER\APP.EXE','--directory',r'C:\OLD\DIR','--icon',r'C:\OLDish\ICON.ICO','--description','preserve','--arguments','argument')
before=f.read_bytes();call(tool,'relocate-file',f,r'C:\OLD',r'D:\NEW');shown=call(lnk,'show',f)
for line in [r'TARGET=C:\OTHER\APP.EXE',r'DIRECTORY=D:\NEW\DIR',r'ICON=C:\OLDish\ICON.ICO','DESCRIPTION=preserve','ARGUMENTS=argument']:
 assert line in shown,(line,shown)
import struct
def prefix(b):
 flags=struct.unpack_from('<I',b,20)[0];at=76
 if flags&1:at+=2+struct.unpack_from('<H',b,at)[0]
 if flags&2:at+=struct.unpack_from('<I',b,at)[0]
 return b[76:at]
assert prefix(before)==prefix(f.read_bytes())
after=f.read_bytes();call(tool,'relocate-file',f,r'Z:\NOTFOUND',r'D:\NEW');assert f.read_bytes()==after
accent=out/'ACCENT.LNK'
call(lnk,'create',accent,'--target',r'C:\OTHER\APP.EXE','--directory','C:\\ÄLD\\DIR')
call(tool,'relocate-file',accent,'C:\\äld','D:\\NEW')
assert r'DIRECTORY=D:\NEW\DIR' in call(lnk,'show',accent)
print('PASS LNK independent fields, Unicode case, prefix boundary, target structure and no-op identity')
