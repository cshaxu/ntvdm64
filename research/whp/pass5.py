from pathlib import Path
import re,subprocess
d=Path('pass5').resolve()
d.mkdir(exist_ok=True)
p=Path('../../src/mvdm-host/dpmi32/dpmimemr.c')
b=p.read_text()
for arg,func in [('Address','VdmAllocateVirtualMemory'),('NewAddress','VdmReallocateVirtualMemory')]:
 i=b.index('    Status = '+func)
 j=b.index('    return(Status);',i)
 part=b[i:j].replace('(PULONG)'+arg,'&linear')
 b=b[:i]+'    ULONG linear;\n'+part+'    if (NT_SUCCESS(Status)) *'+arg+' = (PVOID)(ULONG_PTR)linear;\n'+b[j:]
b=b.replace('*(PULONG)Address','(ULONG)(ULONG_PTR)*Address').replace('(ULONG)*Address','(ULONG)(ULONG_PTR)*Address').replace('(ULONG)OldAddress','(ULONG)(ULONG_PTR)OldAddress')
(d/'dpmimemr.c').write_text(b)
flags=Path('pass4/dpmi32/group.rsp').read_text().splitlines()[0]
flags=' /I'+str(Path('pass4/dpmi32').resolve())+' '+flags+' /we4133 /we4047 /we4311'
(d/'mem.rsp').write_text(flags+'\ndpmimemr.c\n')
with (d/'mem.log').open('w') as log:subprocess.run(['cl','@mem.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True)
