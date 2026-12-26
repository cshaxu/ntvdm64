from pathlib import Path
import subprocess
p=Path('pass3/dos/command')
s=(p/'group.rsp').read_text().splitlines()
src=next(Path(f) for f in s if Path(f).name=='cmdmisc.c')
b=src.read_text().replace('(ULONG)lpszzEnv','(ULONG_PTR)lpszzEnv')
(p/'cmd64.c').write_text(b)
(p/'cmd64.rsp').write_text('/I. '+s[0]+' /I"'+str(src.parent)+'"\ncmd64.c')
subprocess.run(['cl','@cmd64.rsp'],cwd=p,check=True)
r=Path('linktest/debug.rsp')
r.write_text(r.read_text().replace(str(p/'addr/cmdmisc.obj'),str(p/'cmd64.obj')))
