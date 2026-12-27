"""Run one installed Windows desktop with the WHP worker in a fresh observer job."""
import os
import shutil
import subprocess
import sys
from pathlib import Path
from boot import repo, stage, tests, out, sha

def run(version, source, mode, evidence):
    assert version in ('30','31','32')
    assert mode in ('s','3','install') or (version,mode)==('30','r')
    source=Path(source).resolve(strict=True)
    assert evidence.isalnum() and not (out/evidence).exists()
    assert not any(p.is_symlink() or p.is_junction() for p in [source,*source.rglob('*')])
    os.environ['PROBE_ENGINE']='whp'
    ctx=stage()
    root=out/'runtime'
    binary=root/'system32'
    binary.mkdir(parents=True,exist_ok=True)
    for f in ctx['d'].iterdir():
        if f.suffix.lower() in ('.exe','.dll','.com','.sys','.nt','.drv','.fon','.bin','.nls'):
            shutil.copyfile(f,binary/f.name)
    boot=out/'bootroot'
    for name in ('vdmboot.com','vdmfat.dll','insignia.386','mltitask.386'):
        folder=boot/Path(name).stem
        folder.mkdir(parents=True,exist_ok=True)
        shutil.copyfile((repo/'assets/release' if name.endswith('386') else ctx['d'])/name,folder/name)
    print('worker',sha(binary/'ntvdm.exe'),flush=True)
    args=['node',tests/'verify-win3.mjs','--observer',repo/'build/.ninja/fixtures-x64/console-startup-observer.exe',
          '--package-root',root,'--boot-root',boot,'--version',version,'--run-root',out/evidence]
    if mode=='install':
        dos=Path(os.environ['DOS622_ROOT']).resolve(strict=True)
        args.extend(['--kit',source,'--dos-root',dos,'--himem',source/'HIMEM.SY_' if version=='31' else dos/'HIMEM.SYS'])
    else:
        args.extend(['--installed',source])
    if mode!='install':args.extend(['--mode',mode])
    result=subprocess.run(args,cwd=repo,env={**os.environ,'WHP_EXPERIMENT_CPU':'whp'})
    trace=(ctx['home']/'cpu.log').read_text()
    (out/evidence/'engine.txt').write_text(trace)
    assert trace.count('engine whp')==1 and 'engine ccpu' not in trace and '1 exit ' in trace
    result.check_returncode()

if __name__=='__main__':
    run(*sys.argv[1:])
