from pathlib import Path
import subprocess,re
i=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm/v86/monitor/i386')
d=Path('pass12').resolve()
d.mkdir(exist_ok=True)
flags=Path('pass6/mon.rsp').read_text().splitlines()[0].replace('/I. ','/I'+str(Path('pass6').resolve())+' ')
for name in ['int','spcstubs','thread']:
 b=(i/(name+'.c')).read_text()
 if name=='int':
  def irq(m):
   return ('InterlockedAnd(whp_vdm_state,~VDM_INT_HARDWARE);' if 'and dword' in m[0] else 'InterlockedOr(whp_vdm_state,'+m[1]+');')
  b=re.sub(r'_asm\s*\{\s*mov\s+eax,\s*FIXED_NTVDMSTATE_LINEAR\s+lock [^}]*?(VDM_INT_\w+)\s*\}',irq,b)
  b=b.replace('(USHORT)(VdmTib->VdmContext.EFlags) =','*(USHORT*)&VdmTib->VdmContext.EFlags =')
 if name=='thread':
  b=b.replace('THREAD_BASIC_INFORMATION ThreadInfo;', '')
  b=b[:b.index('    InitialContext.ContextFlags =')]+"""    if (GetThreadId(Thread) != GetCurrentThreadId()) {
        fputs("WHP: cross-thread WOW context not supported\\n",stderr);
        abort();
    }
"""+b[b.index('    NewThread = malloc'):]
  b=b[:b.index('    Status = NtQueryInformationThread(')]+"""    NewThread->Teb = NtCurrentTeb();
    NtCurrentTeb()->Vdm = &NewThread->VdmTib;
    NewThread->VdmTib.VdmContext.FloatSave=InitialContext.FloatSave;
    NewThread->VdmTib.VdmContext.SegCs=0xf000;
"""+b[b.index('    // Insert the new thread'):]
  b=b.replace('KGDT_R3_DATA | RPL_MASK','0').replace('KGDT_R3_TEB | RPL_MASK','0')
  b='#include <stdio.h>\n'+b
 (d/(name+'.c')).write_text(b)
q=Path('../../src/mvdm-host/softpc.new/base/support/main.c')
b=re.sub('#error DIVERGENCE MVDM-HOST-DIV-513:.*','  IMPORT ULONG Gdp;',q.read_text())
(d/'main.c').write_text(b)
flags+=' /DVdmQueueInterrupt=1'

(d/'irq.rsp').write_text(flags+'\nint.c spcstubs.c thread.c main.c context.c ../../../src/lib-win32/process-hook/minhook/src/hde/hde64.c\n')
with (d/'irq.log').open('w') as log:subprocess.run(['cl','@irq.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT)
