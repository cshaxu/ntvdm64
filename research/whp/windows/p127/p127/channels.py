from pathlib import Path
import subprocess
for v in ['95','98','ME']:
 for h in ['USER','SYSTEM']:
  hive=Path('O:/W'+v+'C/WINDOWS/'+h+'.DAT')
  cur='0'
  while True:
   p=subprocess.run(['assets/release/reg.exe','list',hive,cur,'256'],capture_output=True)
   if p.returncode:print(p.returncode,p.stderr[:92]);break
   lines=p.stdout.rstrip(b"\r\n").decode('ascii').splitlines()
   for line in lines[1:-1]:
    a=line.split('\t')
    if len(a)<6:continue
    k,n,data=[bytes.fromhex(x).decode('gbk','replace').rstrip('\0') for x in a[3:6]]
    if ('midi' in k.lower() or 'mpu' in k.lower() or 'mpu' in data.lower() or 'midimap' in n.lower() or ('midi' in k.lower() and n.lower() in ('default','currentinstrument','current','instrument','active'))) and len(data)<160:print(v,h,ascii(k[-95:]),ascii(n),ascii(data))
   cur=lines[-1].split('\t')[-1]
   if cur=='END':break
