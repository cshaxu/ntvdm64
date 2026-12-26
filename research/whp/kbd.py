from pathlib import Path
import subprocess
p=Path('xp64/softpc.new/base/keymouse')
s=(p/'group.rsp').read_text().splitlines()
src=next(Path(f) for f in s if f.endswith('keybd_io.c'))
b=src.read_text().replace('   phy_base   = (double_word)KbdSeg << 4;', '   pkio_table=(word *)whp_physical((ULONG_PTR)pkio_table);\n   phy_base   = (double_word)KbdSeg << 4;')
a=b.index('   KbdSeg     = getDS();')
b=b[:a]+b[a:].replace('Start_of_M_area + ((KbdSeg<<4)','whp_physical((KbdSeg<<4)',3)
(p/'kbd.c').write_text('extern unsigned char *whp_physical(unsigned long);\n'+b)
(p/'kbd.rsp').write_text(s[0]+' /I"'+str(src.parent)+'"\nkbd.c')
subprocess.run(['cl','@kbd.rsp'],cwd=p,check=True)
r=Path('linktest/debug.rsp')
r.write_text(r.read_text().replace(str(p/'keybd_io.obj'),str(p/'kbd.obj')))
subprocess.run(['link','@linktest/debug.rsp'],check=True)
