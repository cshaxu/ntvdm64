from pathlib import Path
import subprocess
p=Path('pass4/dpmi32')
r=Path('linktest/pm.rsp')
q=r.read_text()
for name in ['modesw','int31','dpmiint']:
 b=(p/(name+'.c')).read_text().replace('(IntelBase + IntNumber*4)','VdmMapFlat(0, IntNumber*4, VDM_V86)').replace('(IntelBase+FIXED_NTVDMSTATE_LINEAR)','VdmMapFlat(0,FIXED_NTVDMSTATE_LINEAR,VDM_V86)')
 (p/('x'+name+'.c')).write_text(b)
 q=q.replace('dpmi32\\'+name+'.obj','dpmi32\\x'+name+'.obj')
(p/'ivt64.rsp').write_text((p/'group.rsp').read_text().splitlines()[0]+'\nxmodesw.c xint31.c xdpmiint.c')
subprocess.run(['cl','@ivt64.rsp'],cwd=p,check=True)
r.write_text(q)
