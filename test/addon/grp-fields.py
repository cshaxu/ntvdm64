import pathlib, subprocess, sys, hashlib
exe=pathlib.Path(sys.argv[1]); source=pathlib.Path(sys.argv[2]); output=pathlib.Path(sys.argv[3]); output.mkdir(parents=True,exist_ok=False)
f=output/'test.grp';f.write_bytes(source.read_bytes())
def run(*args,ok=True):
 p=subprocess.run([str(exe),*map(str,args)],capture_output=True)
 assert (p.returncode==0)==ok,(args,p.stdout,p.stderr)
 return p.stdout
count=int(run('count',f));assert count>0
name=run('get',f,1,'name').strip();assert name
run('set',f,1,'name','Updated Name');assert run('get',f,1,'name').strip()==b'Updated Name'

original=run('get',f,1,'program').strip();before=f.read_bytes()
run('set',f,1,'program',original.decode('ascii'));assert f.read_bytes()==before
run('set',f,1,'program',r'C:\NEW\EXAMPLE.EXE');assert run('get',f,1,'program').strip()==br'C:\NEW\EXAMPLE.EXE'
after=f.read_bytes();assert sum(int.from_bytes(after[i:i+2],'little') for i in range(0,len(after)-1,2)) & 65535 == 0
run('set',f,count+1,'program','x',ok=False);assert f.read_bytes()==after
run('set',f,1,'bogus','x',ok=False);assert f.read_bytes()==after
(f.parent/(f.name+'.grp-tmp')).write_bytes(b'owner')
run('set',f,1,'program','x',ok=False);assert f.read_bytes()==after and (f.parent/(f.name+'.grp-tmp')).read_bytes()==b'owner'
# Build a bounded tag fixture around a copied group, preserving its original bytes.
import struct
raw=bytearray(source.read_bytes()); tag=struct.unpack_from('<H',raw,6)[0]
assert tag==len(raw), 'expected tagless fixture'
value=b'C:\\OLD\\WORK\x00'
tags=struct.pack('<HHH',0x8101,0,6+len(value))+value+struct.pack('<HHH',0x8123,0,9)+b'XYZ'+struct.pack('<HHH',0xffff,0xffff,0)
raw.extend(tags);struct.pack_into('<H',raw,4,0)
checksum=sum(int.from_bytes(raw[i:i+2],'little') for i in range(0,len(raw)-1,2))&65535
struct.pack_into('<H',raw,4,(-checksum)&65535)
tagfile=output/'tags.grp';tagfile.write_bytes(raw)
assert run('get',tagfile,1,'directory').strip()==br'C:\OLD\WORK'
run('set',tagfile,1,'directory',r'D:\NEW')
assert run('get',tagfile,1,'directory').strip()==br'D:\NEW'
result=tagfile.read_bytes();assert struct.pack('<HHH',0x8123,0,9)+b'XYZ' in result
assert sum(int.from_bytes(result[i:i+2],'little') for i in range(0,len(result)-1,2))&65535==0
corrupt=bytearray(source.read_bytes())
item=struct.unpack_from('<H',corrupt,0x22)[0]
struct.pack_into('<H',corrupt,item+20,0xffff)
bad=output/'bad-command.grp';bad.write_bytes(corrupt)
run('get',bad,1,'program',ok=False)
run('set',bad,1,'program','x',ok=False)
assert bad.read_bytes()==corrupt
# Original Program Manager groups keep empty item slots with a zero offset.
# Do not compact indices: tag item numbers refer to these slots.
empty=bytearray(source.read_bytes())
for i in range(count):struct.pack_into('<H',empty,0x22+2*i,0)
emptyfile=output/'empty.grp';emptyfile.write_bytes(empty)
assert int(run('count',emptyfile))==count and run('show',emptyfile)==b''
for field in ('name','program','icon','directory'):
 assert run('get',emptyfile,1,field).strip()==b''
 run('set',emptyfile,1,field,'x',ok=False)
assert emptyfile.read_bytes()==empty
if count>1:
 sparse=bytearray(source.read_bytes());struct.pack_into('<H',sparse,0x22,0)
 sparsefile=output/'sparse.grp';sparsefile.write_bytes(sparse)
 assert int(run('count',sparsefile))==count
 assert run('get',sparsefile,1,'program').strip()==b''
 assert run('get',sparsefile,2,'program')==run('get',f,2,'program')
 assert sparsefile.read_bytes()==sparse
print('PASS GRP fields, tags, malformed pointers, empty/sparse slots, no-op identity, checksum, bounds and existing temporary preservation')

# A valid low-DWORD prefix must not make a >4 GiB input look bounded.
large = output / 'large.grp'
payload = source.read_bytes()
large.write_bytes(payload)
try:
 marked = subprocess.run(['fsutil', 'sparse', 'setflag', str(large)], capture_output=True)
 assert marked.returncode == 0, (marked.stdout, marked.stderr)
 full_size = (1 << 32) + len(payload)
 with large.open('r+b') as stream:
  stream.seek(full_size - 1); stream.write(b'Z')
 directory_before = set(large.parent.iterdir())
 for arguments in [('count',large),('get',large,1,'program'),('set',large,1,'program','x')]:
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
