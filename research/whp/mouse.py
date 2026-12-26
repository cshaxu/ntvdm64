from pathlib import Path
exec(Path('pass16.py').read_text().split("with (d/'group.log')")[0])
with (d/'mouse.log').open('w') as log:subprocess.run(['cl','@mouse.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True)
