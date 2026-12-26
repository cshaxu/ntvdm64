from pathlib import Path
import struct,sys
p=Path('build/p127')/sys.argv[1]
s=(p/'w9xfat.log.raw').read_bytes()
assert len(s)%520==0
print('vdd',len(s)//520,'guest',len(list(p.glob("FAT?.RAW"))))
for i in range(len(s)//520):
 a,lba=struct.unpack_from('<II',s,i*520)
 b=s[i*520+8:(i+1)*520]; f=p/f'FAT{i+1}.RAW';g=f.read_bytes() if f.exists() else b''
 start=(a>>16)*16+(a&65535)
 print('LBA',lba,'linear',hex(start),'within-page',start%4096,'match',b==g,'vdd marker',b.find(b'MARKER  TXT'),'guest marker',g.find(b'MARKER  TXT'),'first diff',next((j for j,(x,y) in enumerate(zip(b,g)) if x!=y),None))
