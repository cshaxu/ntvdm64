from pathlib import Path
import subprocess,re
d=Path('build/p57a').resolve()
g=Path('build/.ninja/p34a').resolve()
ls=Path('build/p34a/commands.log').read_text().splitlines()
b=Path('src/mvdm-host/softpc.new/base/cvidc/evid_c.h').read_bytes()
i=b.index(b'struct VGAGLOBALSETTINGS')
j=b.index(b'};',i)
b=b[:i]+re.sub(rb'\*(?=\w)',b'* __ptr32 ',b[i:j])+b[j:]
(d/'evid_c.h').write_bytes(b)
for name in ['vglob','ev_glue']:
 l=next(l for l in ls if ' -c ' in l and l.endswith('\\'+name+'.c'))
 f=Path(l.split(' -c ')[1])
 p=d/f.name
 p.write_bytes(f.read_bytes()+b'\n typedef char checkmark[__builtin_offsetof(struct VGAGLOBALSETTINGS,mark_byte)==76?1:-1];\n'.replace(b'__builtin_offsetof',b'offsetof'))
 with (d/(f.stem+'.log')).open('wb') as log:
  cmd=l.rsplit(' /showIncludes',1)[0].replace(' /showIncludes','')+f' /I{f.parent} /Fo{d}/{f.stem}.obj -c {p}'
  if subprocess.run(cmd,cwd=g,stdout=log,stderr=-2).returncode: raise SystemExit(name)
objs=next(l for l in ls if '/out:original-softpc-cvidc.lib' in l).split('/out:original-softpc-cvidc.lib ')[1].strip('"').split()
subprocess.run(['lib.exe','/nologo',f'/out:{d}/video.lib',*[str(d/Path(x).name) if (d/Path(x).name).exists() else x for x in objs]],cwd=g,check=True)
