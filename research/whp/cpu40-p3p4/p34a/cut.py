from pathlib import Path
import re,csv,subprocess,struct
d=Path('build/p34a').resolve()
g=Path('build/.ninja/p34a')
lines=(d/'commands.log').read_text().splitlines()
args=next(l for l in lines if 'link.exe"' in l).split('link.exe"')[1].split(' &&')[0]
objs=re.findall(r'obj/ccpu/\w+.obj',next(l for l in lines if 'lib.exe"' in l and 'original-ccpu386.lib' in l))
keep=[o for o in objs if (Path(o).stem.startswith('c_') and Path(o).stem!='c_main') or Path(o).stem in 'ccpusas4 sasCdef ntthread localfm stubs in out call mov'.split()]
assert len(keep)==27 and len(objs)==130
subprocess.run(['lib.exe','/nologo','/out:core.lib',*keep],cwd=g,check=True)
l=next(l for l in lines if 'c_main.c' in l and ' -c ' in l)
(g/'storage.c').write_bytes(Path('build/.ninja/p386/storage.c').read_bytes())
with (d/'data.log').open('wb') as f:subprocess.run(l.rsplit(' /showIncludes',1)[0].replace(' /showIncludes','')+' /Fostorage.obj -c storage.c',cwd=g,stdout=f,stderr=-2,check=True)
for name in ['core','storage']:
 cmd=args.replace(' original-ccpu386.lib ',' '+('storage.obj ' if name=='storage' else '')+'core.lib ').replace('/out:ntvdm.exe','/out:'+name+'.exe /implib:'+name+'.lib.exp.lib').replace('ntvdm.exe.map',name+'.map')
 (g/(name+'.rsp')).write_text(cmd)
 log=d/(name+'.log')
 with log.open('wb') as f:subprocess.run(['link.exe','@'+name+'.rsp'],cwd=g,stdout=f,stderr=-2)
 syms=set(re.findall('unresolved external symbol (\\S+)',log.read_text()))
 ref={r['symbol'][1:] for r in csv.DictReader(open('build/c40/386-'+name+'.csv'))}
 print(name,len(syms),'added',syms-ref,'removed',ref-syms)
for line in (g/'ntvdm.exe.map').read_text().splitlines():
 if 'compat_worker_monitor_bind_current_thread ' in line:print(line)
data=(g/'obj/dpmi/dpmiint.obj').read_bytes()
ptr,num=struct.unpack_from('<II',data,8)
for i in range(num):
 if data[ptr+18*i:ptr+18*i+7]==b'VdmTib\0':
  sec=struct.unpack_from('<h',data,ptr+18*i+12)[0]
  print('TIB COFF',sec,struct.unpack_from('<I',data,20+40*(sec-1)+16)[0])
