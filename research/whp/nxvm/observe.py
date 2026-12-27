"""Observe the first actual MVDM BOP with an independent NXVM VP. No guest state is shared."""
from pathlib import Path
import subprocess as sp
import shutil
import sys
import os

root = Path.cwd()
graph = root / 'build/.ninja/p34'
base = root / 'build/p124'
out = root / 'build/p139'
out.mkdir(exist_ok=True)
nx = root / 'build/p138'
here = Path(__file__).resolve().parent
source = (base / 'run.inc').read_bytes().replace(b'WHP4C4',b'WHP139')
point = b'if(!ready)bootvp();'
assert source.count(point) == 2
# Replay the bytes captured on the prior qualification before the real VP is live.
probe = b'''if (!ready) {
    extern int observe_bop(const unsigned char *, unsigned);
    static const unsigned char sample[] = {0xc4,0xc4,0x50};
    note("NXVM replay failure=%d",observe_bop(sample,3));
    extern void observe_entry(const unsigned char *, unsigned short, unsigned short, unsigned *, unsigned *, unsigned *, unsigned *);
    unsigned rc=0, why=99, cursor=0;
    observe_entry(CCPU_M, GET_CS_SELECTOR(), GET_EIP(), &rc, &why, &cursor, NULL);
    note("NXVM entry %x:%x status=%u reason=%u cursor=%08x", GET_CS_SELECTOR(),GET_EIP(),rc,why,cursor);
    unsigned fault=0;
    observe_entry(CCPU_M, GET_CS_SELECTOR(), GET_EIP(), &rc, &why, &cursor, &fault);
    note("NXVM IVT status=%u fault=%08x reason=%u cursor=%08x",rc,fault,why,cursor);
    bootvp();
}'''
source = source.replace(point,probe,1)
point = b'int n=op[1]&3; IU32 imm=0;'
assert source.count(point) == 1
probe = b'''{
        static int seen;
        if (!seen++) note("DOS sample %x:%x %02x %02x %02x",
            GET_CS_SELECTOR(),GET_EIP(),op[0],op[1],op[2]);
    }
    '''
(out/'run.inc').write_bytes(source.replace(point,probe+point))
for name in ('cpu.c','engine.inc','mm.inc','verify.py','run16.exe','NTVDMD.DLL','dp.com'):
    shutil.copyfile(base/name,out/name)
(out/'verify.py').write_bytes((base/'verify.py').read_bytes().replace(b'WHP4C4',b'WHP139'))
line = next(l for l in Path('build/p34/commands.log').read_text().splitlines() if 'c_main.c' in l and ' -c ' in l)
flags = line.rsplit(' /showIncludes',1)[0].replace(' /showIncludes','')
sp.run(flags+f' /I{base} /Fo{out}/cpu.obj -c {out}/cpu.c',cwd=graph,check=True)
sp.run(['cl','/nologo','/std:c11','/MT','/O2','/FIwindows.h','/c','/DOBSERVER',
        '/I'+str(here/'src'),'/I'+str(root/'src'),'/Fo'+str(out/'boundary.obj'),str(here/'boundary.c')],check=True)
args = (base/'link.rsp').read_text()
for file in ('cpu.obj','ntvdm.exe','worker.lib','worker.map'):
    assert str(base)+'/'+file in args
    args = args.replace(str(base)+'/'+file,str(out)+'/'+file)
libs = [next(nx.rglob(name+'.lib')) for name in ('x86-core-whp','x86-core-base')]
(out/'link.rsp').write_text(args+' '+' '.join(map(str,[out/'boundary.obj',*libs])))
sp.run(['link.exe','@'+str(out/'link.rsp')],cwd=graph,check=True)
sp.run([sys.executable,'verify.py','--default'],cwd=out,check=True,env={**os.environ,'PROBE_ENGINE':'whp'})
trace = (out/'default.trace').read_text().splitlines()
samples = [line for line in trace if line.startswith('DOS sample')]
replays = [line for line in trace if line.startswith('NXVM replay')]
assert len(samples) == len(replays) == 8
assert all(line.endswith('c4 c4 50') for line in samples),samples
assert all(line.endswith('failure=0') for line in replays),replays
entries = [line for line in trace if line.startswith('NXVM entry')]
assert len(entries) == 8 and all('70:0 status=3 reason=99' in line for line in entries),entries
records = [line for line in trace if line.startswith('NXVM IVT')]
print(entries[0],records[0])
assert len(records) == 8 and all('status=0 fault=00700472 reason=4' in l for l in records),records
print(len(samples),'DOS BOP samples matched, all replays dispatched guest INT 6')
