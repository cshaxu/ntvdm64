from pathlib import Path
import subprocess
p=Path('xp64/softpc.new/host/src')
f=Path('../../src/mvdm-host/softpc.new/host/src/nt_pif.c').resolve()
(p/'pif.rsp').write_text((p/'group.rsp').read_text().splitlines()[0]+' /Fopif.obj\n'+str(f))
subprocess.run(['cl','@pif.rsp'],cwd=p,check=True)
r=Path('linktest/debug.rsp')
r.write_text(r.read_text().replace(str(p/'nt_pif.obj'),str(p/'pif.obj')))
subprocess.run(['link','@linktest/debug.rsp'],check=True)
