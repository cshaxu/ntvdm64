from pathlib import Path
import subprocess,sys,shutil
src=Path(__file__).resolve().parent
root=src.parents[1]
d=root/'build/whp-probe'
d.mkdir(exist_ok=True)
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm')
def run(*args,where=d):
 subprocess.run(args,cwd=where,check=True)
for f in ['rom_test_boundary.h','whp_memory.c','lease.inc','pass6/whp_cpu.c','pass6/regs.c','pass6/core_test.c']:
 (d/f).parent.mkdir(exist_ok=True,parents=True)
 shutil.copyfile(src/f,d/f)
for name,file in [('bios','bios.rsp'),('group','xp64/v86/monitor/i386/group.rsp')]:
 (d/file).parent.mkdir(parents=True,exist_ok=True)
 (d/file).write_text((src/(name+'.in')).read_text().replace('@ROOT@',root.as_posix()))
run(sys.executable,src/'adapt.py')
run(sys.executable,src/'pass6.py')
bios=xp/'softpc.new/base/bios'
b=(bios/'reset.c').read_bytes()
(d/'ivt.c').write_bytes(b[:b.index(b'/* Low Switch Settings */')]+b'\nvoid init_ivt(void){setup_ivt();}\n')
run('cl','@bios.rsp','/I'+str(xp),'ivt.c',bios/'mem_size.c')
run('cl','/nologo','/MT','/I'+str(root/'src'),'/c',root/'src/compat/guest-memory/lease.c')
run(sys.executable,src/'regs.py','--probe')
run('cl','@mon.rsp','regs_test.c','regs.c','whp_cpu.c','../whp_memory.c',where=d/'pass6')
run('link','/nologo','/out:probe.exe','regs_test.obj','regs.obj','whp_cpu.obj','whp_memory.obj','monitor.obj','../lease.obj','../ivt.obj','../mem_size.obj','WinHvPlatform.lib','kernel32.lib','ntdll.lib',where=d/'pass6')
run(d/'pass6/probe.exe')
