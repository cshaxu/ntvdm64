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

# A valid low-DWORD prefix must not make a >4 GiB input look bounded.
large = p.parent / 'large.lnk'
payload = p.read_bytes()
large.write_bytes(payload)
try:
 marked = subprocess.run(['fsutil', 'sparse', 'setflag', str(large)], capture_output=True)
 assert marked.returncode == 0, (marked.stdout, marked.stderr)
 full_size = (1 << 32) + len(payload)
 with large.open('r+b') as stream:
  stream.seek(full_size - 1); stream.write(b'Z')
 directory_before = set(large.parent.iterdir())
 for arguments in [('show',large),('update',large,'--description','changed')]:
  result = subprocess.run([str(exe), *map(str, arguments)], capture_output=True, timeout=20)
  assert result.returncode == 1 and result.stdout == b'', (arguments, result.returncode, result.stdout, result.stderr)
  assert large.stat().st_size == full_size
  with large.open('rb') as stream:
   assert stream.read(len(payload)) == payload
   stream.seek(full_size - 1); assert stream.read(1) == b'Z'
  assert set(large.parent.iterdir()) == directory_before
finally:
 large.unlink(missing_ok=True)
print('PASS sparse >4 GiB valid-prefix input rejected without truncation or output')
