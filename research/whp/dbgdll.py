from pathlib import Path
import subprocess
d=Path('pass18').resolve()
d.mkdir(exist_ok=True)
src=Path('../../src/mvdm-host/dbgdll').resolve()
flags=Path('pass10/dbg.rsp').read_text().splitlines()[0]
flags='/I. /I'+str(src)+' '+flags+' /DNTVDM /DWIN_32 /DDEBUG'
files=['dbgdll','brkpt','data','excptn','module','segment']
for f in files+['dbgdll.h']:
 name=f if f.endswith('.h') else f+'.c'
 b=(src/name).read_text().replace('DWORD IntelMemoryBase','ULONG_PTR IntelMemoryBase').replace('(ULONG)VdmMapFlat','(ULONG_PTR)VdmMapFlat')
 b=b.replace('*(ULONG *)(IntelMemoryBase+FIXED_NTVDMSTATE_LINEAR)','(lpVdmState ? *lpVdmState : 0)')
 if name=='brkpt.c':
  xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm/inc/softpc.h')
  macro=next(x for x in xp.read_text().splitlines() if x.startswith('#define Sim32FlushVDMPointer'))
  b=b.replace('#pragma hdrstop','#pragma hdrstop\n'+macro)
 if name=='dbgdll.h': b='extern PDWORD lpVdmState;\n'+b
 (d/name).write_text(b)
(d/'build.rsp').write_text(flags+'\n'+' '.join(f+'.c' for f in files))
with (d/'cl.log').open('w') as log:subprocess.run(['cl','@build.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True)

(d/'link.rsp').write_text('/nologo /dll /machine:x64 /entry:DbgDllInitialize /def:'+str(src/'ntvdmd.def')+' /out:NTVDMD.DLL kernel32.lib advapi32.lib user32.lib ntdll.lib libcmt.lib libvcruntime.lib libucrt.lib ../linktest/ntvdm.lib '+' '.join(f+'.obj' for f in files))
with (d/'link.log').open('w') as log:subprocess.run(['link','@link.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True)
