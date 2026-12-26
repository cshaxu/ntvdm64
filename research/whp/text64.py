from pathlib import Path
import subprocess
p=Path('pass7/softpc.new/host/src')
s=(p/'group.rsp').read_text().splitlines()
src=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm/softpc.new/host/src/nt_cga.c')
b=src.read_text().replace('(UTINY *)CGA_REGEN_BUFF','Start_of_M_area+CGA_REGEN_BUFF').replace('(UTINY *)MDA_REGEN_BUFF','Start_of_M_area+MDA_REGEN_BUFF')
(p/'text64.c').write_text(b)
(p/'text64.rsp').write_text(s[0]+' /I"'+str(src.parent)+'"\ntext64.c')
subprocess.run(['cl','@text64.rsp'],cwd=p,check=True)
r=Path('linktest/debug.rsp')
r.write_text(r.read_text().replace(str(p/'nt_cga.obj'),str(p/'text64.obj')))
