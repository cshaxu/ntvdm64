from pathlib import Path
import re, subprocess,sys
d=Path('build/c40').resolve()
for a in ['386','486']:
 g=Path('build/.ninja/p'+a)
 lines=(d/f'commands{a}.log').read_text(errors='replace').splitlines()
 args=next(l for l in lines if 'link.exe"' in l).split('link.exe"')[1].split(' &&')[0]
 objs=re.findall(r'obj/ccpu/\w+.obj',next(l for l in lines if 'lib.exe"' in l and 'original-ccpu386.lib' in l))
 print(a,len(objs),args[:180],flush=True)
 for label in ['none','sas','state','loop']:
  def keep(o):
   x=Path(o).stem
   if label=='none':return False
   if label=='loop':return x!='c_main'
   if label=='state' and x.startswith('c_') and x!='c_main':return True
   return x in ['ccpusas4','sasCdef','ntthread','localfm','stubs']
  subset=[o for o in objs if keep(o)]
  if subset:
   subprocess.run(['lib.exe','/nologo','/out:'+label+'.lib',*subset],cwd=g,check=True)
  cmd=args.replace('original-ccpu386.lib',label+'.lib' if subset else '').replace('ntvdm.exe.map',label+'.map').replace('/out:ntvdm.exe','/out:'+label+'.exe /implib:'+label+'_imp.lib')
  assert '/out:ntvdm.exe' not in cmd and 'ntvdm.exe.map' not in cmd
  (g/(label+'.rsp')).write_text(cmd)
  with (d/f'{a}-{label}.log').open('wb') as f:
   r=subprocess.run(['link.exe','@'+label+'.rsp'],cwd=g,stdout=f,stderr=-2)
  print(label,len(subset),r.returncode,flush=True)
