import argparse, hashlib, json, pathlib, struct
p=argparse.ArgumentParser()
p.add_argument('input',type=pathlib.Path)
p.add_argument('output',type=pathlib.Path)
a=p.parse_args()
b=bytearray(a.input.read_bytes()); original=bytes(b)
u16=lambda i:struct.unpack_from('<H',b,i)[0]
u32=lambda i:struct.unpack_from('<I',b,i)[0]
def check(at,size,flags):
    assert size%4==0 and at+size<=len(b)
    if u32(at+flags)&4:
        assert sum(struct.unpack_from('<'+'I'*(size//4),b,at))&0xffffffff==0, 'Invalid CREG checksum'
assert b[:4]==b'CREG' and u16(4)==0 and u16(6)==1 and b[32:36]==b'RGKN'
nav=u32(36); at=u32(8); count=u16(16)
assert nav>=32 and at==32+nav
check(0,32,18); check(32,nav,16)
matches=[]
for block in range(count):
    assert b[at:at+4]==b'RGDB'
    size=u32(at+4)
    assert 32<=size<=len(b)-at and u16(at+14)==block
    check(at,size,12); entry=at+32
    while entry<at+size:
        length=u32(entry)
        if length==0:
            assert not any(b[entry:at+size]); break
        assert 8<=length<=at+size-entry
        if u16(entry+4)!=65535:
            assert length>=20
            n=u16(entry+12); assert n<=length-20
            key=bytes(b[entry+20:entry+20+n]).decode('latin1')
            pos=entry+20+n; values={}; duplicates=set()
            for _ in range(u16(entry+14)):
                assert pos<=entry+length-12
                kind=u32(pos); name=u16(pos+8); sizev=u16(pos+10)
                data=pos+12+name; end=data+sizev
                assert end<=entry+length
                name=bytes(b[pos+12:data]).decode('latin1')
                if name in values: duplicates.add(name)
                values[name]=(kind,data,bytes(b[data:end]))
                pos=end
            desc=values.get('DeviceDesc',(None,None,b''))[2].rstrip(b'\0')
            hw=values.get('HardwareID',(None,None,b''))[2].rstrip(b'\0')
            if desc==b'Creative Labs Sound Blaster' and hw==b'*PNPB000':
                assert not duplicates.intersection({'DeviceDesc','HardwareID','ConfigFlags'}), 'Ambiguous device record'
                matches.append((at,size,entry,key,values))
        entry+=length
    at+=size
assert at==len(b) and len(matches)==1, 'Expected exactly one identified Sound Blaster device'
at,size,entry,key,values=matches[0]
kind,offset,value=values['ConfigFlags']
assert kind==3 and len(value)==4 and value==b'\x05\0\0\0', 'Expected previously disabled device ConfigFlags=5'
b[offset]=4
if u32(at+12)&4:
    struct.pack_into('<I',b,at+28,0)
    total=sum(struct.unpack_from('<'+'I'*(size//4),b,at))&0xffffffff
    struct.pack_into('<I',b,at+28,(-total)&0xffffffff)
check(at,size,12)
diff=[i for i,(x,y) in enumerate(zip(original,b)) if x!=y]
assert diff and set(diff)<=({offset}|set(range(at+28,at+32)))
assert not a.output.exists(), 'Candidate must be fresh'
a.output.write_bytes(b)
r=dict(input=str(a.input.resolve()),output=str(a.output.resolve()),inputSha256=hashlib.sha256(original).hexdigest(),outputSha256=hashlib.sha256(b).hexdigest(),keyLeaf=key,entryOffset=entry,valueOffset=offset,oldValue=value.hex(),newValue=bytes(b[offset:offset+4]).hex(),changedOffsets=diff,blockOffset=at,blockSize=size)
a.output.with_suffix(a.output.suffix+'.json').write_text(json.dumps(r,indent=2)+'\n',encoding='utf-8')
print(json.dumps(r))