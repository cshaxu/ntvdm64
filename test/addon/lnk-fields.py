import subprocess,struct,pathlib,sys
exe=pathlib.Path(sys.argv[1]).resolve();p=pathlib.Path(sys.argv[2]).resolve();p.parent.mkdir(parents=True,exist_ok=True)
def cmd(*args):
 r=subprocess.run([str(exe),*map(str,args)],capture_output=True);assert r.returncode==0,(args,r.stdout,r.stderr);return r.stdout
def prefix(b):
 flags=struct.unpack_from('<I',b,20)[0];at=76
 if flags&1:at+=2+struct.unpack_from('<H',b,at)[0]
 if flags&2:at+=struct.unpack_from('<I',b,at)[0]
 return b[76:at]
cmd('create',p,'--target',r'C:\OLD\APP.EXE','--directory',r'C:\OLD','--description','before')
before=p.read_bytes();cmd('update',p,'--description','after');after=p.read_bytes()
assert prefix(before)==prefix(after)
assert b'after' in after and b'before' not in after
cmd('update',p,'--target',r'D:\NEW\APP.EXE');assert prefix(p.read_bytes())!=prefix(after)
print('PASS unchanged target structure on unrelated edit; target edit rebuilds identity')
