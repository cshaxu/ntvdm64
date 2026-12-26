from pathlib import Path
import subprocess,concurrent.futures,re
d=Path('build/p57a').resolve()
g=Path('build/.ninja/p34a').resolve()
ls=Path('build/p34a/commands.log').read_text().splitlines()
def build(l):
 f=Path(l.split(' -c ')[1])
 p=d/f.name
 b=f.read_bytes()
 b=re.sub(rb'\bIHPE(?=\s*\*)',b'IUH',b)
 p.write_bytes(b)
 with (d/(f.stem+'.log')).open('wb') as log:
  cmd=l.rsplit(' /showIncludes',1)[0].replace(' /showIncludes','')+f' /Fo{d}/{f.stem}.obj -c {p}'
  subprocess.run(cmd,cwd=g,stdout=log,stderr=-2,check=True)
jobs=[l for l in ls if ' -c ' in l and 'generated\\cvidc\\S' in l]
assert len(jobs)==34,len(jobs)
with concurrent.futures.ThreadPoolExecutor(5) as pool:list(pool.map(build,jobs))
objs=next(l for l in ls if '/out:original-softpc-cvidc.lib' in l).split('/out:original-softpc-cvidc.lib ')[1].strip('"').split()
subprocess.run(['lib.exe','/nologo',f'/out:{d}/video.lib',*[str(d/Path(x).name) if Path(x).name.startswith('S') else x for x in objs]],cwd=g,check=True)
