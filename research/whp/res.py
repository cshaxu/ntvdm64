from pathlib import Path
import subprocess,re
d=Path('../.ninja/whp64').resolve()
resources=[]
for i in [654,655,685]:
 l=Path('whole.log').read_text().splitlines()[i]
 l=l.split(' && ')[1][:-1]
 path=d/re.search('/fo([^ ]+)',l)[1]
 path.parent.mkdir(exist_ok=True,parents=True)
 subprocess.run(l,cwd=d,check=True)
 resources.append(str(path))
Path('resources.txt').write_text('\n'.join(resources))
