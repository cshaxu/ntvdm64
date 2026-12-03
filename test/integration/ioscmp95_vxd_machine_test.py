"""Actual authored adapter instructions: nested-entry, lifecycle and hook failures."""
from pathlib import Path
import struct,json
import sys
sys.path.insert(0,str(Path('build/krnlexec/python').resolve()))
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_INTR,UC_HOOK_CODE
from unicorn.x86_const import *
# Signature input fixture, never executed as Microsoft code. The original-media
# execution and actual Windows startup are recorded separately in evidence.
initial=bytearray(0x400000)
initial[0x121a58:0x121a66]=bytes.fromhex('e8d2feffffe89a18000066b8003d')
initial[0x1211cd:0x1211d6]=bytes.fromhex('c6451d52b821000000')
tsrcache,stack,stop=0x123968,0x80000,0x300000
blob=Path(sys.argv[1]).read_bytes()
entry,calls,old,table,diagnostic,control,prior,caller=struct.unpack('<8I',blob[-32:])
ret=0x121a58;handler=0x122ef9;old_handler=0x210000
regs=[UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EFLAGS,UC_X86_REG_EIP]
def fresh():
 u=Uc(UC_ARCH_X86,UC_MODE_32);u.mem_map(0,0x400000);u.mem_write(0,bytes(initial));u.mem_write(0x200000,blob)
 def put(p,v):u.mem_write(p,struct.pack('<I',v))
 put(old,old_handler);put(tsrcache,0xdeadbeef);put(stack,ret)
 u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EFLAGS,0x202);u.reg_write(UC_X86_REG_EAX,0x2a);u.reg_write(UC_X86_REG_ESI,handler)
 return u,put
trace=[]
u,put=fresh()
def baseline(uc,a,size,_):
 if a==old_handler:uc.emu_stop();return
 trace.append((a,uc.reg_read(UC_X86_REG_EFLAGS)&0x200))
u.hook_add(UC_HOOK_CODE,baseline);u.emu_start(entry,old_handler+1,count=200)
assert struct.unpack('<I',u.mem_read(calls,4))[0]==1
assert struct.unpack('<I',u.mem_read(tsrcache,4))[0]==table
cases=[]
for point,enabled in trace:
 if not enabled:continue
 u,put=fresh();state={'injected':False,'nested':False,'saved':None}
 def code(uc,a,size,_):
  if a==old_handler:
   if state['nested']:
    for r,v in zip(regs,state['saved']):uc.reg_write(r,v)
    state['nested']=False
   else:uc.emu_stop()
   return
  if a==point and not state['injected']:
   state['saved']=[uc.reg_read(r) for r in regs];state['injected']=True;state['nested']=True
   put(0x90000,ret);uc.reg_write(UC_X86_REG_ESP,0x90000);uc.reg_write(UC_X86_REG_EAX,0x2a);uc.reg_write(UC_X86_REG_ESI,handler);uc.reg_write(UC_X86_REG_EIP,entry)
 u.hook_add(UC_HOOK_CODE,code);u.emu_start(entry,old_handler+1,count=500)
 assert state['injected'] and not state['nested']
 assert struct.unpack('<I',u.mem_read(calls,4))[0]==1,hex(point)
 assert struct.unpack('<I',u.mem_read(tsrcache,4))[0]==table,hex(point)
 assert struct.unpack('<I',u.mem_read(prior,4))[0]==0xdeadbeef,hex(point)
 assert u.reg_read(UC_X86_REG_EAX)==0x2a and u.reg_read(UC_X86_REG_ESI)==handler and u.reg_read(UC_X86_REG_EFLAGS)==0x202
 cases.append(hex(point))
# After initialization, original ICODE may no longer exist. One-shot guard must
# chain without touching the stale return/handler/cache addresses.
u,put=fresh();put(calls,1);u.mem_unmap(0x120000,0x10000)
u.emu_start(entry,old_handler,count=100)
assert struct.unpack('<I',u.mem_read(calls,4))[0]==1
# Unsupported query fixture: this memory is signature input only; the query
# instructions are never executed. The Microsoft source image is not changed.
u,put=fresh();u.mem_write(ret-0x88b,bytes.fromhex('e82e30000090909090'))
u.emu_start(entry,old_handler,count=150)
assert struct.unpack('<I',u.mem_read(calls,4))[0]==0
assert struct.unpack('<I',u.mem_read(tsrcache,4))[0]==0xdeadbeef
hook_results=[]
for fail in (False,True):
 u,put=fresh();put(old,0);put(stack,stop);u.reg_write(UC_X86_REG_EAX,0)
 def interrupt(uc,n,_):
  ip=uc.reg_read(UC_X86_REG_EIP)
  assert n==0x20 and struct.unpack('<I',uc.mem_read(ip,4))[0]==0x10090
  assert uc.reg_read(UC_X86_REG_EAX)==0x10041 and uc.reg_read(UC_X86_REG_ESI)==entry
  uc.reg_write(UC_X86_REG_ESI,old_handler)
  uc.reg_write(UC_X86_REG_EFLAGS,(uc.reg_read(UC_X86_REG_EFLAGS)&~1)|int(fail))
  uc.reg_write(UC_X86_REG_EIP,ip+4)
 u.hook_add(UC_HOOK_INTR,interrupt);u.emu_start(control,stop,count=100)
 assert (u.reg_read(UC_X86_REG_EFLAGS)&1)==int(fail)
 assert struct.unpack('<I',u.mem_read(old,4))[0]==(0 if fail else old_handler)
 assert struct.unpack('<I',u.mem_read(tsrcache,4))[0]==0xdeadbeef
 hook_results.append(dict(failed=fail,carry=bool(u.reg_read(UC_X86_REG_EFLAGS)&1)))
print(json.dumps(dict(result='pass',scope='authored machine instructions with synthetic nested entries; not proof of Windows interrupt scheduling',nested_entry_instruction_points=cases,interrupt_disabled_instruction_points=[hex(a) for a,f in trace if not f],discarded_icode_after_one_shot='pass',hook_install=hook_results,patched_query_rejected=True),indent=2))
