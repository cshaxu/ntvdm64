from pathlib import Path
def put(p,data):
 p.parent.mkdir(exist_ok=True,parents=True)
 if not p.exists() or p.read_bytes()!=data:p.write_bytes(data)
import re
r=Path.cwd()
d=r/'build/p34'
g=r/'build/.ninja/p34'
src=r/'src'
root=src.as_posix()
for name in ['nt.h','ntrtl.h','vdm.h']:
 b=(r/'build/whp/vdm.h' if name=='vdm.h' else src/'compat/xp-abi'/name).read_text()
 b=b.replace('defined(MONITOR)','(defined(MONITOR) || defined(CPU_40_STYLE))').replace('"../guest-fs/', '"'+root+'/compat/guest-fs/').replace('#ifdef _M_IX86\n#define FIXED','#if defined(_M_IX86) || defined(CPU_40_STYLE)\n#define FIXED')
 put(d/name,b.encode())
o=d/'compat/include'
o.mkdir(parents=True,exist_ok=True)
b=(src/'compat/include/guest_oem_bindings.h').read_text().replace('#ifdef _M_IX86','#if defined(_M_IX86) || defined(CPU_40_STYLE)').replace('before[0x24]','before[0x38]')
put(o/'guest_oem_bindings.h',b.encode())
b=(src/'mvdm-host/softpc.new/host/inc/insignia.h').read_bytes().replace(b'unsigned int         IHPE;',b'unsigned __int64     IHPE;')
put(d/'insignia.h',b)
n=g/'build.ninja'
orig=d/'ninja.in'
if not orig.exists():orig.write_bytes(n.read_bytes())
put(d/'guest86.h',b'#define _X86_ 1\n')
s=orig.read_text().replace(' /D_X86_ ', ' /FI"'+(d/'guest86.h').as_posix()+'" ')
def edit(m):
 l=m[0]
 if '/DCPU_40_STYLE' in l:
  l=l.replace(root+'/compat/xp-abi/nt.h',d.as_posix()+'/nt.h').replace('FLAGS = ','FLAGS = /I"'+d.as_posix()+'" ')
 return l
s=re.sub(r'(?m)^  FLAGS = .*',edit,s)

for h in (src/'compat').rglob('*.h'):
 b=h.read_bytes()
 if h.name!='guest_oem_bindings.h' and b'#include "guest_fs.h"' in b or b'../xp-abi/' in b or h.name in ['vdmapi.h','ntcsrsrv.h','winconp.h']:
  b=b.replace(b'../xp-abi/',d.as_posix().encode()+b'/')
  b=re.sub(rb'#include "(\.\./[^"]+)"',lambda m:b'#include "'+(h.parent/m[1].decode()).resolve().as_posix().encode()+b'"',b)
  put(d/h.relative_to(src),b)
  if h.parent.name in ['xp-abi','include']:put(d/h.name,b)
put(d/'sas.h',(src/'mvdm-host/softpc.new/base/inc/sas.h').read_bytes().replace(b'IHPE    Length_of_M_area',b'PHY_ADDR Length_of_M_area'))
for name in ('nt_error.c','copy_fnc.c','nt_cpu.c'):
 f=src/'mvdm-host/softpc.new/host/src'/name
 b=f.read_bytes().replace(b'SetWindowLong(hDlg, DWL_USER, (LONG)pedgi)',b'SetWindowLongPtr(hDlg, DWLP_USER, (LONG_PTR)pedgi)').replace(b'GetWindowLong(hDlg,DWL_USER)',b'GetWindowLongPtr(hDlg,DWLP_USER)')
 b=re.sub(rb'\(unsigned int\)([lh]_addr)',rb'(ULONG_PTR)\1',b)
 b=b.replace(b'IHPE Length_of_M_area;',b'PHY_ADDR Length_of_M_area;')
 if name=='copy_fnc.c':
  b=b.replace(b'RtlFillMemoryUlong(l_addr4, count, data4);',b'while(l_addr4<h_addr4) *l_addr4++=data4;').replace(b'l_addr += count;',b'').replace(b'RtlFillMemoryUlong(laddr, count << 2, data);',b'while(count--) *laddr++=data;')
 put(d/name,b)
 s=s.replace(' '+str(f).replace(':','$:')+' ',' '+str(d/name).replace(':','$:')+' ')
n.write_text(s)
timer=src/'mvdm-host/softpc.new/host/src/nt_timer.c'
b=timer.read_text()
old=(r/'research/whp/pass14.py').read_text()
exec(old[old.index("b=b.replace('li ="):old.index("(d/'nt_timer.c')")])
put(d/timer.name,b.encode())
dp=src/'mvdm-host/dpmi32/dpmiint.c'
b=dp.read_text().replace('InterlockedOr(State,','_InterlockedOr((volatile long*)State,').replace('InterlockedAnd(State,','_InterlockedAnd((volatile long*)State,')
checks='\nC_ASSERT(sizeof(VDM_TIB)==2224);\nC_ASSERT(FIELD_OFFSET(VDM_TIB,PrinterInfo)==2008);\n'
put(d/dp.name,('#include <intrin.h>\n'+b+checks).encode())
for f in [timer,dp]:
 s=s.replace(' '+str(f).replace(':','$:')+' ',' '+str(d/f.name).replace(':','$:')+' ')
origdef=(g/'generated/ntvdm-wow32-provider.def').read_text()
newdef,num=re.subn(r'=\s*_(\w+)@\d+',r'=\1',origdef)
print('x64 aliases',num)
s=s.replace('/def:generated/ntvdm-wow32-provider.def','/def:x64.def')
n.write_text(s)
f=src/'compat/runtime/guest_threads.c'
h=(f.parent/'thread_context_interface.h').read_text().replace('#ifdef _M_IX86','#if defined(_M_IX86) || defined(_M_X64)').replace('../xp-abi/nt.h',root+'/compat/xp-abi/nt.h')
put(d/'thread64.h',h.encode())
b=f.read_text().replace('../xp-abi/nt.h',root+'/compat/xp-abi/nt.h').replace('compat/runtime/thread_context_interface.h','thread64.h').replace('==0x3c','==0x70').replace('==0x1c','==0x38').replace('#ifndef _WIN64','#if defined(_WIN64)')
put(d/f.name,(b+checks if f.name=='monitor.c' else b).encode())
s=s.replace(' '+str(f).replace(':','$:')+' ',' '+str(d/f.name).replace(':','$:')+' ')
newdef=re.sub(r'(?m)^(\s*)_(\w+)@\d+(?=\s+@\d+\s+NONAME)',r'\1\2',newdef)
put(g/'x64.def',newdef.encode())
n.write_text(s)
s=re.sub(r'(?m)^  FLAGS = .*?/Dfprintf=mvdm_host_fprintf.*$',lambda m:m[0]+' /Dprintf=mvdm_host_printf' if 'unit_obj_host_fprt_obj.dir' in s[max(m.start()-700,0):m.start()] else m[0],s)
n.write_text(s)
v=(r/'tools/build/native/verify-vdm-tib.cmake').read_text().replace('machine EQUAL 332','machine EQUAL 34404').replace('x86 COFF','AMD64 COFF').replace('"_VdmTib"','"VdmTib"').replace('"_compat_worker_monitor_bind_current_thread"','"compat_worker_monitor_bind_current_thread"').replace('length EQUAL 8','length EQUAL 16').replace('storage LESS 1652','storage LESS 2224')
put(d/'verify64.cmake',v.encode())
s=s.replace((r/'tools/build/native/verify-vdm-tib.cmake').as_posix(),(d/'verify64.cmake').as_posix())
n.write_text(s)

f=src/'compat/worker/monitor.c'
b=f.read_text().replace('../xp-abi/nt.h',root+'/compat/xp-abi/nt.h').replace('#include "../xp-abi/vdm.h"', '#define CPU_40_STYLE 1\n#include "vdm.h"\n')
put(d/f.name,(b+checks if f.name=='monitor.c' else b).encode())
s=s.replace(' '+str(f).replace(':','$:')+' ',' '+str(d/f.name).replace(':','$:')+' ')
n.write_text(s)
