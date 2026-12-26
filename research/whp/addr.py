from pathlib import Path
import subprocess
r=Path('linktest/debug.rsp')
q=r.read_text()
for group in ['command','dem']:
 p=Path('pass3/dos')/group
 s=(p/'group.rsp').read_text().splitlines()
 h=Path('../../src/mvdm-host/inc/softpc.h').read_text()
 h=h.replace('(((ULONG)usSeg << 4) + usOff)','whp_physical(((ULONG)(usSeg) << 4) + (usOff))')
 (p/'softpc.h').write_text('extern unsigned char *whp_physical(unsigned long);\n'+h)
 files=[Path(f) for f in s[1:] if f and 'GetVDMAddr' in Path(f).read_text() and not f.endswith('demmisc.c')]
 (p/'addr.rsp').write_text('/I. '+s[0]+' /Foaddr\\\n'+'\n'.join(map(str,files)))
 (p/'addr').mkdir(exist_ok=True)
 subprocess.run(['cl','@addr.rsp'],cwd=p,check=True)
 for f in files:
  q=q.replace(str(p/(f.stem+'.obj')),str(p/'addr'/(f.stem+'.obj')))
r.write_text(q)
subprocess.run(['link','@linktest/debug.rsp'],check=True)
