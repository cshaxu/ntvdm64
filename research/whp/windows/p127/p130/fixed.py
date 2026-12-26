from pathlib import Path
import sys,subprocess,hashlib,os,stat,json
home=Path(__file__).resolve().parent.parent/'p127'
base=Path(sys.argv[1]).resolve()
out=Path(sys.argv[2]).resolve()
assert out.is_relative_to(home) and out.parent.parent==home and out.name=='copy'
assert base.parent.parent==Path('O:/tmp/n64') and base.name.upper()=='WINDOWS'
assert base.parent.name.lower() in ('w98c7','wmec7') and (base/'.ntvdm64-guest-owner').read_text().strip().lower()==str(out).lower()
hive=base/'USER.DAT'
assert not hive.is_symlink() and hive.stat().st_nlink==1
reg=home/'addon/reg.exe'
def scan(f):
 cur='0'
 found={}
 while True:
  lines=subprocess.check_output([reg,'list',f,cur,'256']).decode('ascii').splitlines()
  for line in lines[1:-1]:
   kind,number,typ,key,value,data=line.split('\t')
   if bytes.fromhex(key).lower().endswith(b'multimedia\\midimap'):
    found[bytes.fromhex(value).decode('ascii')]=(number,typ,data)
  cur=lines[-1].split('\t')[-1]
  if cur=='END':return found,lines[0]
rows,head=scan(hive)
assert rows['UseScheme'][2]=='00000000'
port='Roland MPU-401'
values={'CurrentInstrument':port.encode().ljust(len(bytes.fromhex(rows['CurrentInstrument'][2])),b'\x00').hex(),'AutoScheme':'00000000'}
actions=[head.rsplit('\t',1)[0]]
for k,new in values.items():
 n,t,old=rows[k]
 actions.append('\t'.join(['SET',n,t,t,old,new]))
batch=out/'mapper.txt'
batch.write_text('\n'.join(actions)+'\n')
candidate=out/'user.mpu'
subprocess.run([reg,'batch',hive,candidate,batch],check=True)
after,_=scan(candidate)
assert all(after[k][2].lower()==new for k,new in values.items())
before=hive.read_bytes()
modified=candidate.read_bytes()
assert base.parent.name.lower()=='w98c7'
assert len(before)==len(modified)
# Only update equal-width value payloads. The hive's allocation information is not part of these settings.
desired=bytearray(before)
for k,new in values.items():
 pos=int(rows[k][0])
 key=k.encode('ascii')
 assert before[pos+12:pos+12+len(key)]==key
 start=pos+12+len(key)
 end=start+len(bytes.fromhex(new))
 assert before[start:end]==bytes.fromhex(rows[k][2]) and modified[start:end]==bytes.fromhex(new)
 desired[start:end]=modified[start:end]
block=before.rfind(b'RGDB',0,min(int(rows[k][0]) for k in values))
assert block>=0 and not before[block+12]&4
assert all(block<i<block+int.from_bytes(before[block+4:block+8],'little') for i,(x,y) in enumerate(zip(before,desired)) if x!=y)
candidate.write_bytes(desired)
assert scan(candidate)[0]==after
attrs=hive.stat().st_file_attributes
import ctypes as c
if attrs&1:os.chmod(hive,stat.S_IWRITE)
with hive.open('r+b') as o:
 o.write(candidate.read_bytes())
 o.truncate()
assert c.windll.kernel32.SetFileAttributesW(str(hive),attrs)
assert scan(hive)[0]==after
(out/'mapper-receipt.json').write_text(json.dumps({'before':head,'device':port,'auto':False,'after':hashlib.sha256(hive.read_bytes()).hexdigest()}))
candidate.unlink()
