from pathlib import Path
import subprocess
p=Path('pass3/dos/dem')
s=(p/'group.rsp').read_text().splitlines()
src=next(Path(f) for f in s if Path(f).name=='demsrch.c')
b=src.read_text()
for ident in ['DirectoryInfo','DirInfo',' DirInfo','FileName','pwc','PathName->Buffer','pFFindEntry->FindBuffer','LastDirInfo']:
 b=b.replace('(ULONG)'+ident,'(ULONG_PTR)'+ident)
(p/'dem.h').write_text((src.parent/'dem.h').read_text())
(p/'dosdef.h').write_text((src.parent/'dosdef.h').read_text().replace('PVOID       pFFindEntry;', 'ULONG       pFFindEntry;'))
b=b.replace('->pFFindEntry,pFFindEntry);','->pFFindEntry,~pFFindEntry->FFindId);').replace('!= (DWORD)pFFindEntry','!= ~pFFindEntry->FFindId')
b=b.replace('#include "dem.h"', '#include "dem.h"\nC_ASSERT(sizeof(SRCHDTA)==43);\nC_ASSERT(sizeof(DIRENT)==32);')
(p/'srch64.c').write_text(b)
(p/'srch64.rsp').write_text('/I. '+s[0]+' /I"'+str(src.parent)+'"\nsrch64.c')
subprocess.run(['cl','@srch64.rsp'],cwd=p,check=True)
r=Path('linktest/dos.rsp')
r.write_text(r.read_text().replace(str(p/'addr/demsrch.obj'),str(p/'srch64.obj')))
