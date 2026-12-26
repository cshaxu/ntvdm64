from pathlib import Path
import re,subprocess
d=Path('build/c40').resolve()
for a in ('386','486'):
 g=Path('build/.ninja/p'+a)
 for name in ['none','sas','state','loop']:
  cmd=(g/(name+'.rsp')).read_text()
  if name in ['none','sas']:
   missing=set(re.findall(r'external symbol (\S+)',(d/f'{a}-{name}.log').read_text()))
   lines=(g/'generated/ntvdm-wow32-provider.def').read_text().splitlines()
   body=[l for l in lines if not any(re.search(r'\b'+x+r'\b',l.split(';')[0]) for x in missing)]
   (g/(name+'.def')).write_text('\n'.join(body)+'\n')
   cmd=cmd.replace('generated/ntvdm-wow32-provider.def',name+'.def')+' '+ ' '.join('/include:_'+x for x in missing)
  (g/(name+'-trace.rsp')).write_text(cmd+' /verbose:lib')
  with (d/f'{a}-{name}-trace.log').open('wb') as f:subprocess.run(['link.exe','@'+name+'-trace.rsp'],cwd=g,stdout=f,stderr=-2)
