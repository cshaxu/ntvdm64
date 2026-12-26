from pathlib import Path
import subprocess,concurrent.futures,re
from collections import Counter
d=Path.cwd()
out=d/'outer'
out.mkdir(exist_ok=True)
graph=d.parent/'.ninja/whp64'
items=[]
for i,l in enumerate(Path('whole.log').read_text().splitlines()):
 if 'cl.exe"' not in l: continue
 src=Path(l.split(' -c ')[-1])
 if 'mvdm-host' in src.parts or 'cvidc' in src.parts or src.name=='ccpu_host.c':continue
 flags=l.split('cl.exe"')[1].split('/Fo')[0].replace('/showIncludes','').replace('/DCPU_40_STYLE /DNEW_CPU /DCCPU /DC_VID /DSPC386','/DCPU_30_STYLE /DMONITOR /DC_VID /DX86GFX /DARCX86').replace('/DSPC486','')
 if 'src' in src.parts and ('compat' in src.parts or 'ntvdm-exe' in src.parts):
  flags+=' /DMONITOR'
 name=str(i)+'_'+src.stem
 items.append((name,flags,src))
def compile(args):
 name,flags,src=args
 rsp=out/(name+'.rsp')
 rsp.write_text(flags+' /Fo"'+str(out/(name+'.obj'))+'" /c "'+str(src)+'"')
 with (out/(name+'.log')).open('w') as log:return subprocess.run(['cl','@'+str(rsp)],cwd=graph,stdout=log,stderr=subprocess.STDOUT).returncode
items.sort(key=lambda x:x[2].name!='mvdm_standalone_worker.c')
with concurrent.futures.ThreadPoolExecutor(3) as pool:print(Counter(pool.map(compile,items)))
