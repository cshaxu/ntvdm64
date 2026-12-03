from pathlib import Path
import sys,struct,json
sys.path=[p for p in sys.path if Path(p or '.').resolve()!=Path(__file__).resolve().parent];sys.path.insert(0,str(Path('build/krnlexec/python').resolve()))
from unicorn import *
from unicorn.x86_const import *
# Synthetic native headers: this fixture tests ownership/refusal, not boot.
blob=Path(sys.argv[1]).read_bytes()
bios=bytearray([0x55]*512)
struct.pack_into('<HH',bios,0x24,0x90,0x70)
struct.pack_into('<HH',bios,0x90,0xa2,0x70)
struct.pack_into('<5H8s',bios,0xa2,0xb4,0x70,0xa8c0,0x1ec,0x211,b'LPT3    ')
struct.pack_into('<5H8s',bios,0xb4,0xc6,0x70,0x8000,0x1ec,0x21e,b'COM2    ')
bios=bytes(bios)
entry=struct.unpack_from('<H',blob,8)[0]
rows=[]
for case in ['good','open-lpt3','open-com2','wrong-name','cycle','duplicate','bad-provider']:
 u=Uc(UC_ARCH_X86,UC_MODE_16);u.mem_map(0,0x100000);u.mem_write(0x20000,blob);u.mem_write(0x700,bios)
 def put(p,v):u.mem_write(p,struct.pack('<H',v))
 for r,v in [(UC_X86_REG_CS,0x2000),(UC_X86_REG_DS,0x2000),(UC_X86_REG_ES,0x3000),(UC_X86_REG_BX,0x100),(UC_X86_REG_SS,0x5000),(UC_X86_REG_SP,0x8000),(UC_X86_REG_EFLAGS,0x202)]:u.reg_write(r,v)
 # Invoke request interrupt with the request address set exactly as strategy does.
 u.mem_write(0x20000+18,struct.pack('<HH',0x100,0x3000));u.mem_write(0x30100,bytes(32))
 put(0x58000,0xff0);put(0x58002,0x3000)
 if case=='wrong-name':u.mem_write(0x7ac,b'BAD!')
 if case=='cycle':u.mem_write(0x724,struct.pack('<HH',0x24,0x70))
 if case.startswith('open-'):
  put(0x40200,1);put(0x40205,0x80);u.mem_write(0x40207,struct.pack('<HH',0xa2 if case=='open-lpt3' else 0xb4,0x70))
 u.mem_write(0x607c1,struct.pack('<II',0x600007e1,0x600007e1))
 before=bytes(u.mem_read(0x700,512));services=[]
 def interrupt(uc,n,_):
  ax=uc.reg_read(UC_X86_REG_AX);services.append((n,ax));flags=uc.reg_read(UC_X86_REG_EFLAGS)&~1
  if n==0x2f and ax==0xe7a3:
   if case=='duplicate':uc.reg_write(UC_X86_REG_AX,0x4956)
  elif n==0x2f and ax==0xe7a4:
   uc.reg_write(UC_X86_REG_ES,0x6000);uc.reg_write(UC_X86_REG_AX,0xffff if case=='bad-provider' else 0x4956);uc.reg_write(UC_X86_REG_CX,1);uc.reg_write(UC_X86_REG_BX,0x7c1);uc.reg_write(UC_X86_REG_DI,0x7c5)
  elif n==0x21 and ax==0x3519:uc.reg_write(UC_X86_REG_ES,0xf000);uc.reg_write(UC_X86_REG_BX,0x1000)
  elif n==0x2f and ax==0x1216:
   if uc.reg_read(UC_X86_REG_BX)==0:uc.reg_write(UC_X86_REG_ES,0x4000);uc.reg_write(UC_X86_REG_DI,0x200)
   else:flags|=1
  elif n==0x21 and ax==0x5200:uc.reg_write(UC_X86_REG_ES,0x70);uc.reg_write(UC_X86_REG_BX,2)
  elif n==0x21 and ax==0x352f:uc.reg_write(UC_X86_REG_ES,0xf000);uc.reg_write(UC_X86_REG_BX,0x1000)
  else:raise AssertionError((n,hex(ax)))
  uc.reg_write(UC_X86_REG_EFLAGS,flags)
 u.hook_add(UC_HOOK_INTR,interrupt);u.emu_start(0x20000+entry,0x30ff0,count=10000)
 status=struct.unpack('<H',u.mem_read(0x30103,2))[0]
 after=bytes(u.mem_read(0x700,512))
 if case=='good':
  assert status==0x100
  ptr=struct.unpack('<HH',after[0x90:0x94]);assert ptr[1]==0x2000
  h=bytes(u.mem_read(0x20000+ptr[0],36));assert h[10:18]==b'LPT3    ' and h[28:36]==b'COM2    '
  assert h[18:22]==struct.pack('<HH',0xc6,0x70)
  assert all(a==b for i,(a,b) in enumerate(zip(before,after)) if i not in list(range(0x90,0x94))+list(range(0xb0,0xb8)))
  assert struct.unpack('<II',after[0xb0:0xb8])==(0x600007e1,0x600007e1)
  bridge=struct.unpack('<I',u.mem_read(0x607c1,4))[0]
  assert bridge>>16==0x2000
  u.mem_write(0x7b4,struct.pack('<I',0x31000100))
  testregs={UC_X86_REG_EAX:0x12345678,UC_X86_REG_EBX:0x23456789,UC_X86_REG_ECX:0x34567890,UC_X86_REG_EDX:0x456789ab,UC_X86_REG_ESI:0x56789abc,UC_X86_REG_EDI:0x6789abcd,UC_X86_REG_EBP:0x789abcde,UC_X86_REG_ESP:0x8000,UC_X86_REG_DS:0x4444,UC_X86_REG_ES:0x3333,UC_X86_REG_FS:0x5555,UC_X86_REG_GS:0x6666,UC_X86_REG_EFLAGS:0xa47}
  for r,v in testregs.items():u.reg_write(r,v)
  u.reg_write(UC_X86_REG_CS,0x2000)
  before_stack=bytes(u.mem_read(0x58000,16))
  u.emu_start(0x20000+(bridge&0xffff),0x31100,count=100)
  assert all(u.reg_read(r)==v for r,v in testregs.items())
  assert bytes(u.mem_read(0x58000,16))==before_stack
 else:assert status==0x810c and before==after
 rows.append(dict(case=case,status=hex(status),bios_changed_offsets=[hex(i) for i,(a,b) in enumerate(zip(before,after)) if a!=b]))
print(json.dumps(dict(result='pass',scope='actual relocation instructions, synthetic device headers and mocked DOS lookup services',cases=rows),indent=2))
