from pathlib import Path
import struct, json, sys, hashlib
sys.path.insert(0,str(Path('build/krnlexec/python').resolve()))
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_INTR
from unicorn.x86_const import *

blob=Path('build/pdb-external-study/pdb-test.bin').read_bytes()
(control,area,thread,service,diagnostic,ready,fault,calls,prior,pa,pt,ir,cr,ih,ac,debug_input,display_pdbs,previous_debug,debug_calls)=struct.unpack('<19I',blob[-76:])
raw=Path('build/vmm-external-study/original-expanded.bin').read_bytes()
assert hashlib.sha256(raw).hexdigest()=='bae0a8c385da1e1e5f0df920e54ed0fcb72ef1255234763b7aa8a0a643af1c0c'
u=Uc(UC_ARCH_X86,UC_MODE_32);u.mem_map(0,0x400000);u.mem_write(0x200000,blob)
def put(a,v):u.mem_write(a,struct.pack('<I',v))
def get(a):return struct.unpack('<I',u.mem_read(a,4))[0]
vm=0x50000;dos=0x60000;stack=0x180000;stop=0x190000;vmm=0x100000
u.mem_write(0x703,struct.pack('<H',dos>>4));put(vm+4,0)
u.mem_write(vmm,raw[0x24240:0x242a1]);put(vmm+2,0x80004);put(vmm+0x5b,0x80000)
put(0x80000,dos+0x330)
# All later uses in the original service must reference the relocated globals.
put(vmm+0x0c,0x81000);put(vmm+0x19,0x82000);put(vmm+0x24,0x80008)
put(vmm+0x3c,0x80004);put(vmm+0x47,0x80004)
u.mem_write(dos+0x330,struct.pack('<HH',0x4567,0x1234))
u.mem_write(stop,b'\xc3');u.mem_write(0x110000,b'\xc3')
hooked={};notifications=[];debug_output=[];fatals=[]
u.mem_write(0x110010,b'\xb0\x35\x0c\0\xc3')
def interrupt(uc,n,_):
 assert n==0x20
 ip=uc.reg_read(UC_X86_REG_EIP);sid=get(ip)
 if sid==0x100be:
  fatals.append(uc.reg_read(UC_X86_REG_ESI));uc.emu_stop();return
 elif sid==0x10001:uc.reg_write(UC_X86_REG_EBX,vm)
 elif sid==0x100c3:debug_output.append(chr(uc.reg_read(UC_X86_REG_EAX)&255))
 elif sid==0x100c2:
  ptr=uc.reg_read(UC_X86_REG_ESI)
  while True:
   ch=bytes(uc.mem_read(ptr,1))[0];ptr+=1
   if not ch:break
   debug_output.append(chr(ch))
 elif sid==0x10004:
  uc.reg_write(UC_X86_REG_EFLAGS,uc.reg_read(UC_X86_REG_EFLAGS)&~0x40)
 elif sid in (0x15000e,0x15800d):
  notifications.append([sid,uc.reg_read(UC_X86_REG_EDX),uc.reg_read(UC_X86_REG_ECX),uc.reg_read(UC_X86_REG_ESI)])
  if sid==0x15800d:
   sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EIP,get(sp));uc.reg_write(UC_X86_REG_ESP,sp+4);return
 elif sid==0x1004a: pass
 else:
  assert sid==0x10090,hex(sid)
  register_service(uc)
 uc.reg_write(UC_X86_REG_EIP,ip+4)
def register_service(uc):
 sid=uc.reg_read(UC_X86_REG_EAX);hooked[sid]=uc.reg_read(UC_X86_REG_ESI)
 uc.reg_write(UC_X86_REG_ESI,vmm if sid==0x10142 else (0x110010 if sid==0x100c4 else 0x110000))
 uc.reg_write(UC_X86_REG_EFLAGS,uc.reg_read(UC_X86_REG_EFLAGS)&~1)
u.hook_add(UC_HOOK_INTR,interrupt)
def run(entry,ret=stop,handle=vm,limit=1000):
 put(stack,ret);put(stack+4,stop);u.reg_write(UC_X86_REG_ESP,stack)
 u.reg_write(UC_X86_REG_EBX,handle);u.emu_start(entry,ret,count=limit)
u.reg_write(UC_X86_REG_EAX,0);run(control)
assert get(ready)==33 and get(fault)==0 and get(0x80000)==dos+0x332
# Real qualified callers, only their loader relocations changed.
ar=0x12004e;u.mem_write(ar-0x4e,raw[0x19c000:0x19c04e]+b'\xc3');put(ar-0x2e,0x80010);put(0x80010,dos+0x330)
tr=0x1300b6;u.mem_write(tr-0x4b,raw[0x8b96b:0x8b9b6]+b'\xc3');put(tr-0x3d,0x80020);put(0x80020,dos+0x330)
for entry,ret,slot,mask in [(area,ar,0x80010,35),(thread,tr,0x80020,39)]:
 before=bytes(u.mem_read(dos,0x400));code=bytes(u.mem_read(ret-0x40,0x41))
 u.reg_write(UC_X86_REG_EFLAGS,0x246);run(entry,ret)
 assert get(ready)==mask and get(slot)==dos+0x332 and get(fault)==0
 assert bytes(u.mem_read(dos,0x400))==before and bytes(u.mem_read(ret-0x40,0x41))==code
 assert u.reg_read(UC_X86_REG_EFLAGS)==0x246
 run(entry,ret);assert get(slot)==dos+0x332 # No double adjustment.
# Exercise original Get_Set_Real_DOS_PSP against deliberately unequal PSP/DTA.
u.reg_write(UC_X86_REG_ECX,0);run(service);assert u.reg_read(UC_X86_REG_EAX)&0xffff==0x1234
u.reg_write(UC_X86_REG_EAX,0x2345);u.reg_write(UC_X86_REG_ECX,1);run(service)
assert bytes(u.mem_read(dos+0x330,4))==struct.pack('<HH',0x4567,0x2345)
# Register and exercise independent affected operations.
handler=0x140000;callback=0x150000;frame=0x70000
u.mem_write(handler,raw[0x19f0f4:0x19f1bd]);u.mem_write(callback,raw[0x1af24a:0x1af284])
for a,v in [(handler+0x24,0x80100),(handler+0x60,0x80104),(handler+0x85,0x91000),(handler+0x92,0x80108),(callback+8,0x80100),(callback+13,0x80104),(0x80100,dos),(0x80104,0x100),(0x80108,0x90000)]:put(a,v)
u.reg_write(UC_X86_REG_EAX,0x2f);u.reg_write(UC_X86_REG_ESI,handler);run(ir)
assert u.reg_read(UC_X86_REG_ESI)==ih and get(ready)==47
u.reg_write(UC_X86_REG_ESI,callback);run(cr)
assert u.reg_read(UC_X86_REG_ESI)==ac and get(ready)==63
u.reg_write(UC_X86_REG_EBP,frame);u.mem_write(vm+0x100,b'\x01\0\0\0')
u.mem_write(dos+0x334,struct.pack('<HH',0x9999,0x4217))
run(ac)
assert bytes(u.mem_read(vm+0x100,4))==b'\x31\0\x45\x23'
assert notifications[-1][0]==0x15800d and notifications[-1][1]==0x2345
put(frame+28,0x1122);run(ih)
assert notifications[-1]==[0x15000e,0x2345,0x4217,0x23450]
assert u.reg_read(UC_X86_REG_EFLAGS)&1
u.mem_write(0x900af,b'\x03abc\r');u.mem_write(0x91000,raw[0x1a00f5:0x1a00fb])
u.mem_write(0x92000,b'\x20'+bytes(40));put(frame+60,0x9200);put(frame+20,0)
put(frame+28,0x4810);run(ih)
assert bytes(u.mem_read(0x92000,6))==b'\x20\x03abc\r' and get(frame+28)==0
put(frame+28,0x4810);run(ih)
assert bytes(u.mem_read(0x92000,7))==b'\x20\x04exit\r'
assert bytes(u.mem_read(dos+0x330,4))==struct.pack('<HH',0x4567,0x2345)
# A different owner must not consume the pending command.
u.mem_write(vm+0x102,struct.pack('<H',0x9999));put(frame+28,0x4810)
before=bytes(u.mem_read(0x92000,40));run(ih)
assert u.reg_read(UC_X86_REG_EFLAGS)&1 and bytes(u.mem_read(0x92000,40))==before
# A second VM resolves PSP through its own high linear base, preserving owner.
vm2=0x51000;put(vm2+4,0x10000)
u.mem_write(dos+0x10000+0x330,struct.pack('<HH',0x7777,0x5678))
u.mem_write(vm2+0x100,b'\x01\0\0\0');run(ac,handle=vm2)
assert bytes(u.mem_read(vm2+0x102,2))==struct.pack('<H',0x5678)
assert notifications[-1][1]==0x5678 and notifications[-1][3]==0x66780
u.mem_write(vm2+0x102,struct.pack('<H',0x9876));run(ac,handle=vm2)
assert bytes(u.mem_read(vm2+0x102,2))==struct.pack('<H',0x9876)
assert bytes(u.mem_read(dos+0x10000+0x330,2))==struct.pack('<H',0x7777)
# Qualified debug option uses the true PSP and leaves the original reader alone.
dr=0x160080;u.mem_write(dr,raw[0x199080:0x199188])
u.mem_write(0x23450+0x16,struct.pack('<H',0x1234));u.mem_write(0x23450+0x2c,struct.pack('<H',0x4321))
u.mem_write(0x12340+0x16,struct.pack('<H',0x1234))
run(debug_input,dr,limit=100000)
assert 'PDB 2345 parent=1234 environment=4321' in ''.join(debug_output)
assert get(debug_calls)==1 and u.reg_read(UC_X86_REG_EAX)&255==0,(get(debug_calls),hex(u.reg_read(UC_X86_REG_EAX)))
assert not u.reg_read(UC_X86_REG_EFLAGS)&0x40
assert bytes(u.mem_read(dr+0x101,4))==struct.pack('<I',0x330)
# Other callers and cancelled input retain the original service result.
run(debug_input)
assert get(debug_calls)==1 and u.reg_read(UC_X86_REG_EAX)&255==ord('5')
u.mem_write(0x110010,b'\xb0\x35\x38\xc0\xc3')
run(debug_input,dr)
assert get(debug_calls)==1 and u.reg_read(UC_X86_REG_EFLAGS)&0x40
# Unknown caller leaves its slot untouched and does not claim readiness.
put(ready,1);put(0x80010,dos+0x330);u.mem_write(ar-0x35,b'\x90');run(area,ar)
assert get(ready)==1 and get(0x80010)==dos+0x330
u.reg_write(UC_X86_REG_EAX,2);run(control);assert get(fault)&2 and len(fatals)==1
print(json.dumps({'result':'pass','scope':'mocked VMM service boundaries plus original PSP read/write instructions; not a guest boot','checks':['three cache corrections','DTA preserved','PSP read/write','one-shot','flags preserved','unknown caller rejected','incomplete init rejected','callback registration','application ownership','exit notification','DOSKey first and repeated reads']},indent=2))
