from pathlib import Path
import re,struct,collections,csv,difflib
def pe(p):
 b=p.read_bytes()
 def unpack(fmt,off):return struct.unpack_from('<'+fmt,b,off)
 hdr=unpack('I',60)[0]
 machine,nsects,_,_,_,size,_=unpack('HHIIIHH',hdr+4)
 addr=unpack('I',hdr+24+(112 if machine==34404 else 96))[0]
 def pos(x):
  for i in range(nsects):
   length,va,raw,ptr=unpack('IIII',hdr+24+size+40*i+8)
   if va<=x<va+raw:return ptr+x-va
  raise ValueError(x)
 base,n,m,fn,nt,ot=unpack('IIIIII',pos(addr)+16)
 out={base+i:[] for i in range(n) if unpack('I',pos(fn)+4*i)[0]}
 for i in range(m):
  no=unpack('H',pos(ot)+2*i)[0]
  ptr=pos(unpack('I',pos(nt)+4*i)[0])
  out[no+base].append(b[ptr:b.index(b'\0',ptr)].decode())
 print(p.parent.name,hex(machine),len(b),len(out),m)
 return out
for name,ref in [('p34','p486'),('p34a','p386')]:
 d=Path('build')/name
 g=Path('build/.ninja')/name
 if not (g/'ntvdm.exe').exists():continue
 old=pe(g.parent/ref/'ntvdm.exe')
 new=pe(g/'ntvdm.exe')
 print('diff',[(k,old.get(k),new.get(k)) for k in sorted(set(old)|set(new)) if old.get(k)!=new.get(k)][:6])
 for case in ['core','storage']:
  if not (d/(case+'.log')).exists():continue
  lines=(d/(case+'.log')).read_text()
  syms=collections.defaultdict(set)
  for row in lines.splitlines():
   if 'unresolved external symbol ' in row:syms[row.split('external symbol ')[1].split()[0]].add(row.split(' : error')[0])
  base={r['symbol'][1:] for r in csv.DictReader(open('build/c40/'+ref[1:]+'-'+case+'.csv'))}
  print(case,len(syms),set(syms)==base)
  with (d/(case+'.csv')).open('w',newline='') as f:
   w=csv.writer(f);w.writerow(['name','consumers'])
   for x in sorted(syms):w.writerow([x,';'.join(sorted(syms[x]))])
 logs=(d/'baseline.log').read_text(errors='replace')
 locations=set(re.findall(r'([^/\\\n]+?)\((\d+)\)\s*: warning (C4311|C4312|C4302):',logs))
 print('ptr sites',len(locations),collections.Counter('CVIDC' if f.startswith(('SEVID','SINIT')) else f for f,_,_ in locations).most_common(8))
 with (d/'pointer.csv').open('w',newline='') as f:
  w=csv.writer(f);w.writerow(['file','line','warning']);w.writerows(sorted(locations))
 print('config', (d/'commands.log').read_text().count('/DSPC486'))
for f in ['nt_error.c','nt_cpu.c','nt_timer.c','copy_fnc.c','dpmiint.c','insignia.h','sas.h']:
 orig=next(Path('src/mvdm-host').rglob(f))
 lines=list(difflib.ndiff(orig.read_bytes().decode('latin1').splitlines(),(Path('build/p34')/f).read_bytes().decode('latin1').splitlines()))
 print(f,sum(l.startswith('+ ') for l in lines),sum(l.startswith('- ') for l in lines))
