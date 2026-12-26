from pathlib import Path
import collections,csv
d=Path('build/c40')
for a in ['386','486']:
 m={}
 for l in Path('build/.ninja/p'+a+'/ntvdm.exe.map').read_text(errors='replace').splitlines():
  p=l.split()
  if 'original-ccpu386:' in l and len(p)>3:m[p[1]]=('func' if 'f' in p[3:] else 'data',p[-1].split(':')[-1])
 for label in ['none','sas','state','loop','core','storage']:
  for sym in ('_Cpu','_Video','_Sas'):m[sym]=('data','ccpusas4.obj' if sym=='_Sas' else 'localfm.obj')
  s=collections.defaultdict(set)
  if label in ('none','sas'):label+='-trace'
  for x in ['CPL','CR','DR','FLAGS','GR','IP','M','MODE','SAR','SR','STAR','TR']:m['_CCPU_'+x]=('data','c_main.obj')
  for x in ['_pg_end','_in_C','_took_relative_jump','_took_absolute_toc']:m[x]=('data','c_main.obj')
  for l in (d/f'{a}-{label}.log').read_text(errors='replace').splitlines():
   if 'unresolved external symbol ' in l:s[l.split('external symbol ')[1].split()[0]].add(l.split(' : error')[0])
  print(a,label,len(s),collections.Counter(m.get(x,('?', '?'))[0] for x in s))
  if False:
   print(collections.Counter(m.get(x,('?', '?'))[1] for x in s))
   if label=='state':print(*s)
  with (d/f'{a}-{label}.csv').open('w',newline='') as f:
   w=csv.writer(f);w.writerow(['symbol','type','provider','references'])
   for x in sorted(s):w.writerow([x,*m.get(x,('?','?')),';'.join(sorted(s[x]))])
