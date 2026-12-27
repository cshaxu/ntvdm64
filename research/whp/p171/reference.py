"""Relink the prior execution model with this build's unchanged dependencies."""
from pathlib import Path
import re, subprocess as sp
root=Path.cwd()
out=root/'build/p171'
out.mkdir(exist_ok=True)
graph=root/'build/.ninja/p34'
commands=Path('build/p34/commands.log').read_text().splitlines()
old='12031da8d9'
def previous(name):
    return sp.check_output(['git','show',old+':research/whp/windows/p124/'+name])
for name in ('engine.inc','mm.inc','run.inc'):
    (out/name).write_bytes(previous(name))
script=previous('make.py').decode().split('# DOS DTA')[0]
exec(script.replace('build/p124','build/p171'),{})
def compile_unit(name,stem,source):
    line,=[s for s in commands if s.endswith('\\'+name)]
    args=line.split('cl.exe"')[1].split(' -c ')[0].replace('/DNTVDM_DUAL_CPU','')
    args=re.sub('/Fo[^ ]+',lambda _:f'/Fo{out}/{stem}.obj',args)
    rsp=out/(stem+'.rsp')
    rsp.write_text(args+' -c '+str(source))
    sp.run(['cl','@'+str(rsp)],cwd=graph,check=True)
compile_unit('cpu.c','old',out/'cpu.c')
compile_unit('mvdm_standalone_worker.c','entry',root/'src/ntvdm-exe/softpc/mvdm_standalone_worker.c')
link,=[s.split('link.exe"')[1].split(' &&')[0] for s in commands if 'link.exe"' in s]
if 'WinHvEmulation.lib' not in link:
    link+=' WinHvEmulation.lib /delayload:WinHvEmulation.dll'
link=re.sub(r' dual_\w+.obj','',link).replace('/out:ntvdm.exe',f'/out:{out}/p149.exe /implib:{out}/p149.lib').replace('/map:ntvdm.exe.map',f'/map:{out}/p149.map')
for lib,member,obj in [('original-ccpu386','c_main','old'),('softpc-bindings','mvdm_standalone_worker','entry')]:
    archive=lib+'.lib'
    cmd,=[s.split('lib.exe"')[1].rstrip('"') for s in commands if '/out:'+archive in s]
    original,=[name for name in cmd.split() if name.endswith('/'+member+'.obj')]
    rsp=out/(lib+'.rsp')
    rsp.write_text(cmd.replace(archive,str(out/archive)).replace(original,str(out/(obj+'.obj'))))
    sp.run(['lib','@'+str(rsp)],cwd=graph,check=True)
    link=link.replace(' '+archive,' '+str(out/archive))
(out/'oldlink.rsp').write_text(link)
sp.run(['link','@'+str(out/'oldlink.rsp')],cwd=graph,check=True)
