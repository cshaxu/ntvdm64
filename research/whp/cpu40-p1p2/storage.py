from pathlib import Path
import re,csv,subprocess
d=Path('build/c40').resolve()
for a in ['386','486']:
 g=Path('build/.ninja/p'+a)
 l=next(l for l in (d/f'commands{a}.log').read_text().splitlines() if 'c_main.c' in l and ' -c ' in l)
 src=Path(l.split(' -c ')[1]).read_text(encoding='latin1')
 names=[r['symbol'][1:] for r in csv.DictReader((d/f'{a}-core.csv').open()) if r['type']=='data']
 body=[]
 for n in names:
  decl=re.search(r'(?m)^(?:GLOBAL\s+|ISM32\s+)[^;\n]*?\b'+n+r'\b[^;]*;',src)
  assert decl,n
  body.append((decl.start(),decl.group()))
 defs='\n'.join(x[1] for x in sorted(body))
 print(a,len(body),len(defs.splitlines()))
 (g/'storage.c').write_text('\n'.join(src.splitlines()[:207])+'\n'+defs+'\n',encoding='latin1')
 with (d/f'{a}-storage.log').open('wb') as f:
  r=subprocess.run(l.rsplit(' /showIncludes',1)[0].replace(' /showIncludes','')+' /Fostorage.obj -c storage.c',cwd=g,stdout=f,stderr=-2)
  if r.returncode:continue
  cmd=(g/'core.rsp').read_text().replace(' core.lib ',' storage.obj core.lib ').replace('/out:core.exe','/out:storage.exe').replace('core_imp.lib','storage_imp.lib').replace('core.map','storage.map')
  (g/'storage.rsp').write_text(cmd)
  subprocess.run(['link.exe','@storage.rsp'],cwd=g,stdout=f,stderr=-2)
