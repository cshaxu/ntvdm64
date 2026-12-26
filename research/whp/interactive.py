import subprocess as sp,sys
from pathlib import Path
s=sp.STARTUPINFO()
s.dwFlags=1
s.wShowWindow=0
for mode in sys.argv[1:]:
 Path('console-'+mode+'.log').unlink(missing_ok=True)
 p=sp.run([sys.executable,'console.py',mode],creationflags=sp.CREATE_NEW_CONSOLE,startupinfo=s)
 print(mode,p.returncode,Path('console-'+mode+'.log').read_text()[:740])

 p.check_returncode()
