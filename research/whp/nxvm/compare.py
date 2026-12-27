"""Isolate the cost of the original real-mode VGA shortcut without changing the product."""
from pathlib import Path
import subprocess as sp
import shutil
import os
import sys
import hashlib
import time
import statistics

root = Path.cwd()
base = root / 'build/p124'
out = root / 'build/p141'
graph = root / 'build/.ninja/p34'
out.mkdir(exist_ok=True)
for name in ('cpu.c','engine.inc','mm.inc','NTVDMD.DLL','run16.exe','vga.com','neg.com','bench.py','neg.py','verify.py'):
    shutil.copyfile(base/name,out/name)
for name in ('verify.py','bench.py','neg.py'):
    p = out/name
    p.write_bytes(p.read_bytes().replace(b'WHP4C4',b'WHP141'))
text = (base/'run.inc').read_text().replace('WHP4C4','WHP141')
start = text.index('  if(handled==2&&bulk_op()')
end = text.index('  if(handled==2||handled==4)',start)
assert 'ccpu(97);' in text[start:end]
line = next(l for l in Path('build/p34/commands.log').read_text().splitlines() if 'c_main.c' in l and ' -c ' in l)
flags = line.rsplit(' /showIncludes',1)[0].replace(' /showIncludes','')
for mode,src in [('batch',text),('emulator',text[:start]+text[end:])]:
    (out/'run.inc').write_text(src)
    sp.run(flags+f' /I{base} /Fo{out}/cpu.obj -c {out}/cpu.c',cwd=graph,check=True)
    args = (base/'link.rsp').read_text()
    for file in ('cpu.obj','ntvdm.exe','worker.lib','worker.map'):
        assert str(base)+'/'+file in args
        args = args.replace(str(base)+'/'+file,str(out)+'/'+file)
    (out/'link.rsp').write_text(args)
    sp.run(['link.exe','@'+str(out/'link.rsp')],cwd=graph,check=True)
    shutil.copyfile(out/'ntvdm.exe',out/(mode+'.exe'))

samples = {'batch':[], 'emulator':[], 'ccpu40':[]}
with (out/'samples.tsv').open('w') as report:
    print('round\tmode\tengine\tseconds\tsha256',file=report)
    for i in range(5):
        modes=list(samples)
        for mode in modes[i%3:]+modes[:i%3]:
            engine = 'ccpu40' if mode == 'ccpu40' else 'whp'
            image = out / ('emulator.exe' if mode=='emulator' else 'batch.exe')
            shutil.copyfile(image,out/'ntvdm.exe')
            digest=hashlib.sha256(image.read_bytes()).hexdigest()
            env={**os.environ,'PROBE_ENGINE':engine}
            if i==0 and mode!='ccpu40':
                sp.run([sys.executable,'neg.py'],cwd=out,env=env,check=True)
            start=time.perf_counter()
            sp.run([sys.executable,'bench.py'],cwd=out,env=env,check=True)
            elapsed=time.perf_counter()-start
            trace=(out/'vga.trace').read_bytes()
            assert (b'engine ccpu' if mode=='ccpu40' else b'engine whp') in trace
            samples[mode].append(elapsed)
            print(i,mode,engine,round(elapsed,4),digest,sep='\t',file=report,flush=True)
for mode,v in samples.items():
    print(mode,statistics.median(v),min(v),max(v))
