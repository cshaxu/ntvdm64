from pathlib import Path
d=Path('scratch/p124').resolve()
mirror=Path('src/mvdm-host').resolve()
cpu=(mirror/'softpc.new/base/ccpu386/c_main.c').read_text(encoding='latin1')
# Keep the XP simulate frame, interrupt state and instruction decoder shared.
for old,new in (
 ('LOCAL volatile IUM32', 'const struct cpu_backend *c_cpu_backend;\nvolatile IUM32'),
 ('LOCAL IBOOL c_cpu_take_event','GLOBAL IBOOL c_cpu_take_event'),
 ('InitNpx(disableNpx);','if (c_cpu_backend) c_cpu_backend->reset(); else InitNpx(disableNpx);'),
 ('ccpu(FALSE);','if (c_cpu_backend) c_cpu_backend->execute(ccpu); else ccpu(FALSE);'),
 ('mvdm_softpc_ccpu_wait_signal();','mvdm_softpc_ccpu_wait_signal();\n      if (c_cpu_backend) c_cpu_backend->wake();'),
 ('cpu_heartbeat = countval;', 'cpu_heartbeat = countval;\n      if (c_cpu_backend) c_cpu_backend->deadline(countval);'),
 ('DO_INST:', 'DO_INST: if (single_step && !c_cpu_backend->batch(&single_step,p)) return;'),
):
 if cpu.count(old)!=1:raise RuntimeError(old)
 cpu=cpu.replace(old,new)
(d/'cpu.c').write_bytes(('#include "cpu_backend.h"\n'+cpu).encode('latin1'))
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
