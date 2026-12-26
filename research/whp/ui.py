from pathlib import Path
import subprocess
d=Path('pass17')
d.mkdir(exist_ok=True)
p=Path('../../src/mvdm-host/softpc.new/host/src/nt_hosts.c').resolve()
flags=Path('pass15/group.rsp').read_text().splitlines()[0]
(d/'ui.rsp').write_text(flags+' /DNTVDM /DMVDM_OPEN_CONSOLE /Fo'+str(d/'nt_hosts.obj')+' /c '+str(p))
subprocess.run(['cl','@pass17/ui.rsp'],check=True)
