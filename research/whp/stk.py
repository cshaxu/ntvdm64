from pathlib import Path
import subprocess
p=Path('pass4/dpmi32')
(p/'stk.c').write_text((p/'stack.c').read_text().replace('ULONG VdmStackPointer;', 'PUCHAR VdmStackPointer;').replace('(ULONG) VdmMapFlat(', 'VdmMapFlat(').replace('(IntelBase + InterruptNumber*4)','VdmMapFlat(0, InterruptNumber*4, VDM_V86)'))
(p/'stk.rsp').write_text((p/'group.rsp').read_text().splitlines()[0]+'\nstk.c')
subprocess.run(['cl','@stk.rsp'],cwd=p,check=True)
r=Path('linktest/pm.rsp')
r.write_text(r.read_text().replace(r'dpmi32\stack.obj',r'dpmi32\stk.obj'))
