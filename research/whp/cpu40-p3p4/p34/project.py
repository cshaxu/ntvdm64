from pathlib import Path
def put(p,data):
 p.parent.mkdir(exist_ok=True,parents=True)
 if not p.exists() or p.read_bytes()!=data:p.write_bytes(data)
import re
r=Path.cwd()
d=r/'scratch/p34'
g=r/'build/.ninja/p34'
src=r/'src'
root=src.as_posix()
for name in ['nt.h','ntrtl.h','vdm.h']:
 b=(r/'scratch/whp/vdm.h' if name=='vdm.h' else src/'compat/xp-abi'/name).read_text()
 b=b.replace('defined(MONITOR)','(defined(MONITOR) || defined(CPU_40_STYLE))').replace('"../guest-fs/', '"'+root+'/compat/guest-fs/').replace('#ifdef _M_IX86\n#define FIXED','#if defined(_M_IX86) || defined(CPU_40_STYLE)\n#define FIXED')
 if name=='vdm.h':
  b=b[:b.rindex('#endif')]+'C_ASSERT(sizeof(VDM_TIB)==2224);\nC_ASSERT(FIELD_OFFSET(VDM_TIB,PrinterInfo)==2008);\n#endif\n'
 if name=='ntrtl.h':
  # The x64 SDK has no import for the XP extended integer helpers.
  a=b.index('NTSYSAPI LARGE_INTEGER NTAPI RtlExtendedLargeIntegerDivide')
  z=b.index('static inline void InitializeListHead',a)
  if b[a:z].count('NTSYSAPI')!=2:raise RuntimeError('integer helper declarations')
  b=b[:a]+"""static inline LARGE_INTEGER RtlExtendedLargeIntegerDivide(LARGE_INTEGER value, ULONG divisor, PULONG remainder){
 if(remainder)*remainder=(ULONG)(value.QuadPart%divisor);
 value.QuadPart/=divisor;
 return value;
}
static inline LARGE_INTEGER RtlExtendedIntegerMultiply(LARGE_INTEGER value, LONG factor){
 value.QuadPart*=factor;
 return value;
}
"""+b[z:]
 put(d/name,b.encode())
o=d/'compat/include'
o.mkdir(parents=True,exist_ok=True)
b=(src/'compat/include/guest_oem_bindings.h').read_text().replace('#ifdef _M_IX86','#if defined(_M_IX86) || defined(CPU_40_STYLE)').replace('before[0x24]','before[0x38]')
put(o/'guest_oem_bindings.h',b.encode())
b=(src/'mvdm-host/softpc.new/host/inc/insignia.h').read_bytes().replace(b'unsigned int         IHPE;',b'unsigned __int64     IHPE;')
put(d/'insignia.h',b)
n=g/'build.ninja'
if ' /D_X86_ ' not in n.read_text():raise RuntimeError('configure the graph before projection')
put(d/'guest86.h',b'#define _X86_ 1\n')
s=n.read_text().replace(' /D_X86_ ', ' /FI"'+(d/'guest86.h').as_posix()+'" ')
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
# Compile the original timer and DPMI owner. Keep ABI assertions with the
# projected VDM header instead of appending code to an XP translation unit.

origdef=(g/'generated/ntvdm-wow32-provider.def').read_text()
newdef,num=re.subn(r'=\s*_(\w+)@\d+',r'=\1',origdef)
print('x64 aliases',num)
s=s.replace('/def:generated/ntvdm-wow32-provider.def','/def:x64.def')
f=src/'compat/runtime/guest_threads.c'
h=(f.parent/'thread_context_interface.h').read_text().replace('#ifdef _M_IX86','#if defined(_M_IX86) || defined(_M_X64)').replace('../xp-abi/nt.h',root+'/compat/xp-abi/nt.h')
put(d/'thread64.h',h.encode())
b=f.read_text().replace('../xp-abi/nt.h',root+'/compat/xp-abi/nt.h').replace('compat/runtime/thread_context_interface.h','thread64.h').replace('==0x3c','==0x70').replace('==0x1c','==0x38').replace('#ifndef _WIN64','#if defined(_WIN64)')
put(d/f.name,b.encode())
s=s.replace(' '+str(f).replace(':','$:')+' ',' '+str(d/f.name).replace(':','$:')+' ')
newdef=re.sub(r'(?m)^(\s*)_(\w+)@\d+(?=\s+@\d+\s+NONAME)',r'\1\2',newdef)
put(g/'x64.def',newdef.encode())
s=re.sub(r'(?m)^  FLAGS = .*?/Dfprintf=mvdm_host_fprintf.*$',lambda m:m[0]+' /Dprintf=mvdm_host_printf' if 'unit_obj_host_fprt_obj.dir' in s[max(m.start()-700,0):m.start()] else m[0],s)
v=(r/'tools/build/native/verify-vdm-tib.cmake').read_text().replace('machine EQUAL 332','machine EQUAL 34404').replace('x86 COFF','AMD64 COFF').replace('"_VdmTib"','"VdmTib"').replace('"_compat_worker_monitor_bind_current_thread"','"compat_worker_monitor_bind_current_thread"').replace('length EQUAL 8','length EQUAL 16').replace('storage LESS 1652','storage LESS 2224')
put(d/'verify64.cmake',v.encode())
s=s.replace((r/'tools/build/native/verify-vdm-tib.cmake').as_posix(),(d/'verify64.cmake').as_posix())

f=src/'compat/worker/monitor.c'
b=f.read_text().replace('../xp-abi/nt.h',root+'/compat/xp-abi/nt.h').replace('#include "../xp-abi/vdm.h"', '#define CPU_40_STYLE 1\n#include "vdm.h"\n')
put(d/f.name,b.encode())
s=s.replace(' '+str(f).replace(':','$:')+' ',' '+str(d/f.name).replace(':','$:')+' ')
# Bind the original generated video units into Ninja once. Function addresses
# and external globals are host-sized. The interpreter's register slots are IUH.
video=src/'mvdm-host/softpc.new/base/cvidc'
def substitute(source,content):
 target=d/source.name
 put(target,content)
 key=' '+str(source).replace(':','$:')+' '
 row,=[line for line in s.splitlines() if line.startswith('build CMakeFiles'+chr(92)+'unit_obj_') and key in line]
 return s.replace(row,row.replace(key,' '+str(target).replace(':','$:')+' '))
# COMMAND stores an absent standard handle as a 32-bit -1.
f=src/'mvdm-host/dos/command/cmdexec.c'
raw=f.read_bytes()
key=b'(HANDLE) FETCHDWORD(pStdHandles->'
if raw.count(key)!=3:raise RuntimeError(f)
s=substitute(f,raw.replace(key,b'(HANDLE)(LONG_PTR)(LONG) FETCHDWORD(pStdHandles->'))
units=list((g/'generated/cvidc').glob('S*.c'))
if len(units)!=34:raise RuntimeError('unexpected video unit set')
for unit in units:
 f=unit.with_stem(unit.stem.upper())
 start,end=f.read_bytes().split(b'/* CODE inline section    */')
 if re.search(rb'IHPE\s*\*',start):raise RuntimeError(f)
 end=re.sub(rb'(extern\s+)IHPE(\s+j_)',rb'\1unsigned __int64\2',end)
 s=substitute(f,start+b'/* CODE inline section    */\n#define IHPE IUH'+end)
layout=(video/'evid_c.h').read_bytes()
i=layout.index(b'struct VGAGLOBALSETTINGS')
j=layout.index(b'};',i)
put(d/'evid_c.h',layout[:i]+re.sub(rb'\*(?=\w)',b'* __ptr32 ',layout[i:j])+layout[j:])
for f in (video/'ev_glue.c',video.parent/'cpu/src/evid/vglob.c'):
 s=substitute(f,f.read_bytes()+b'\ntypedef char mark_offset[offsetof(struct VGAGLOBALSETTINGS,mark_byte)==76?1:-1];\n')
dual=r/'scratch/p124'
for f,target in ((src/'mvdm-host/softpc.new/base/ccpu386/c_main.c','cpu.c'),
                 (src/'mvdm-host/dos/dem/demsrch.c','demsrch.c')):
 key=' '+str(f).replace(':','$:')+' '
 line,=[l for l in s.splitlines() if l.startswith('build CMakeFiles'+chr(92)+'unit_obj_') and key in l]
 s=s.replace(line,line.replace(key,' '+str(dual/target).replace(':','$:')+' '))
 if target=='demsrch.c':
  start=s.index('  FLAGS = ',s.index(line.split(': ')[0]+': '))
  s=s[:start]+s[start:].replace('  FLAGS = ',f'  FLAGS = /I{f.parent} ',1)
# One generic SDK-only object and the NTVDM adapter enter this worker only.
put(dual/'cpu_backend.h',(r/'research/whp/p159/cpu_backend.h').read_bytes())
def flags_at(source):
 row,=[l for l in s.splitlines() if l.startswith('build CMakeFiles'+chr(92)+'unit_obj_') and str(source).replace(':','$:')+' ' in l]
 return s.index('  FLAGS = ',s.index(row))
i=flags_at(d/'cmdexec.c')
s=s[:i]+s[i:].replace('  FLAGS = ',f'  FLAGS = /I{root}/mvdm-host/dos/command ',1)
i=flags_at(src/'ntvdm-exe/softpc/mvdm_standalone_worker.c')
s=s[:i]+s[i:].replace('  FLAGS = ','  FLAGS = /DNTVDM_DUAL_CPU ',1)
i=flags_at(dual/'cpu.c')
cpu_flags=s[i:s.index('\n',i)].split(' = ',1)[1]
s+="""
rule dual_compile
  command = cl /nologo /showIncludes $flags /Fo$out -c $in
  deps = msvc
"""
objects=[]
for name in (d/'dual.txt').read_text().splitlines():
 unit=r/name
 obj='dual_'+unit.stem+'.obj'
 flags='/O2 /MT /std:c11' if unit.stem=='machine' else cpu_flags+f' /I{src} /I{dual}'
 if unit.stem=='engine':flags+=f' /FI{r}/research/whp/p159/dual_trace.h'
 s+=f"build {obj}: dual_compile {str(unit).replace(':','$:')}\n  flags = {flags}\n"
 objects.append(obj)
link='/out:ntvdm.exe '
if s.count(link)!=1:raise RuntimeError('worker link')
extra=' '.join(objects)
s=s.replace('ntvdm.exe.map: CUSTOM_COMMAND ',f'ntvdm.exe.map: CUSTOM_COMMAND {extra} ',1)
s=s.replace(link,link+extra+' /largeaddressaware:no /base:0x14000000 WinHvPlatform.lib delayimp.lib /delayload:WinHvPlatform.dll ')
n.write_text(s)
