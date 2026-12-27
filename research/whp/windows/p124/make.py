from pathlib import Path
d=Path('build/p124').resolve()
mirror=Path('src/mvdm-host').resolve()
cpu=(mirror/'softpc.new/base/ccpu386/c_main.c').read_text(encoding='latin1')
# Keep the XP simulate frame, interrupt state and instruction decoder shared.
for old,new in (
 ('c_cpu_init IFN0()\n      {','c_cpu_init IFN0()\n      { engine_start();'),
 ('InitNpx(disableNpx);','engine_reset(disableNpx);'),
 ('ccpu(FALSE);','engine_execute();'),
 ('mvdm_softpc_ccpu_wait_signal();','engine_wake();'),
 ('cpu_heartbeat = countval;', 'cpu_heartbeat = countval; engine_deadline(countval);'),
 ('c_cpu_terminate IFN0()\n      {','c_cpu_terminate IFN0()\n      { engine_stop();'),
 ('DO_INST:', 'DO_INST: if(single_step && !engine_batch(&single_step))return;'),
):
 if cpu.count(old)!=1:raise RuntimeError(old)
 cpu=cpu.replace(old,new)
(d/'cpu.c').write_bytes(('#include "engine.inc"\n'+cpu+'#include "run.inc"\n').encode('latin1'))

# DOS DTA contains a four-byte search cookie even on a 64-bit host.
src=mirror/'dos/dem/demsrch.c'
p=d
b=src.read_text()
for ident in ['DirectoryInfo','DirInfo',' DirInfo','FileName','pwc','PathName->Buffer','pFFindEntry->FindBuffer','LastDirInfo']:
 b=b.replace('(ULONG)'+ident,'(ULONG_PTR)'+ident)
(p/'dem.h').write_text((src.parent/'dem.h').read_text())
(p/'dosdef.h').write_text((src.parent/'dosdef.h').read_text().replace('PVOID       pFFindEntry;', 'ULONG       pFFindEntry;'))
b=b.replace('->pFFindEntry,pFFindEntry);','->pFFindEntry,~pFFindEntry->FFindId);').replace('!= (DWORD)pFFindEntry','!= ~pFFindEntry->FFindId')
b=b.replace('#include "dem.h"', '#include "dem.h"\nC_ASSERT(sizeof(SRCHDTA)==43);\nC_ASSERT(sizeof(DIRENT)==32);')
(d/'demsrch.c').write_text(b)
