"""Isolate the batch bound without changing the worker graph or tracked source."""
from pathlib import Path
import subprocess as sp

out=Path('build/p171').resolve()
out.mkdir(exist_ok=True)
graph=Path('build/.ninja/p34')
commands=Path('build/p34/commands.log').read_text().splitlines()
args,=[s.split('cl ',1)[1] for s in commands if '/Fodual_engine.obj ' in s]
flags,source=args.split(' -c ')
text=Path(source).read_text()
assert text.count('budget=1024;')==1
(out/'engine.c').write_text(text.replace('budget=1024;', 'budget=96;'))
rsp=out/'control.rsp'
rsp.write_text(flags.replace('/Fodual_engine.obj',f'/Fo{out}/control.obj')+f' /I{Path(source).parent} -c {out}/engine.c')
sp.run(['cl','@'+str(rsp)],cwd=graph,check=True)
link,=[s.split('link.exe"')[1].split(' &&')[0] for s in commands if 'link.exe"' in s]
link=link.replace('dual_engine.obj',str(out/'control.obj')).replace('/out:ntvdm.exe',f'/out:{out}/control.exe /implib:{out}/control.lib')
rsp.write_text(link.replace('/map:ntvdm.exe.map',f'/map:{out}/control.map'))
sp.run(['link','@'+str(rsp)],cwd=graph,check=True)
