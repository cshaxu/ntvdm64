from pathlib import Path
import subprocess,sys,re
d=Path('build/p120').resolve()
g=Path('build/.ninja/p34').resolve()
lines=Path('build/p34/commands.log').read_text().splitlines()
l=next(l for l in lines if 'c_main.c' in l and ' -c ' in l)
s=Path(l.split(' -c ')[1]).read_bytes().decode('latin1').splitlines()
def part(a,b):return '\n'.join(s[a-1:b])+'\n'
cpu=part(1,len(s))
cpu=cpu.replace('InitNpx(disableNpx);','if(use_whp)whp_reset();else InitNpx(disableNpx);').replace('mvdm_softpc_ccpu_wait_signal();','whp_wake();').replace('c_cpu_terminate IFN0()\n      {','c_cpu_terminate IFN0()\n      { whp_end();')
cpu=cpu.replace('ccpu(FALSE);','if(use_whp)whp_execute(FALSE);else ccpu(FALSE);').replace('LOCAL VOID ccpu\n','static void whp_execute(ISM32);\nLOCAL VOID ccpu\n').replace('c_cpu_init IFN0()\n      {','c_cpu_init IFN0()\n      { whp_start();')
cpu=cpu.replace('cpu_heartbeat = countval;', 'cpu_heartbeat = countval; if(use_whp)ev_update(countval);')
cpu=cpu.replace('DO_INST:',"""DO_INST:
 if(single_step){
  if(single_step==1 || cpu_interrupt_map || cpu_heartbeat==1 || !bulk_op())return;
  --single_step;
  ++retired;
 }
""")
cpu='static void ev_update(unsigned);static int bulk_op(void);static unsigned retired;\n'+cpu
(d/'cpu.c').write_bytes(('static int use_whp;static void whp_start(void),whp_end(void),whp_reset(void),whp_wake(void);\n'+cpu+'\n#include "run.inc"\n').encode('latin1'))
def run(cmd,log):
 with (d/log).open('wb') as out:r=subprocess.run(cmd,cwd=g,stdout=out,stderr=-2)
 if r.returncode:
  print('\n'.join(x[-170:] for x in (d/log).read_text(errors='replace').splitlines() if 'error ' in x)[:850]);sys.exit(1)
flags=l.rsplit(' /showIncludes',1)[0].replace(' /showIncludes','')
run(flags+f' /Fo{d}/cpu.obj -c {d}/cpu.c','cl.log')
cmd=(g/'storage.rsp').read_text().replace('original-softpc-cvidc.lib',str(d/'video.lib')).replace(' storage.obj ',f' {d}/cpu.obj WinHvPlatform.lib ').replace('/out:storage.exe',f'/out:{d}/ntvdm.exe /largeaddressaware:no /base:0x14000000').replace('storage.lib.exp.lib',f'{d}/worker.lib').replace('storage.map',f'{d}/worker.map')
(d/'link.rsp').write_text(cmd)
src=Path('src/mvdm-host/dos/dem/demsrch.c').resolve()
b=src.read_text()
p=d
rules=Path('research/whp/srch.py').read_text()
exec(rules[rules.index('for ident in'):rules.index("(p/'srch64.c')")])
(d/'demsrch.c').write_text(b)
ll=next(x for x in lines if ' -c ' in x and x.endswith('demsrch.c'))
run(ll.rsplit(' /showIncludes',1)[0].replace(' /showIncludes','')+f' /I{src.parent} /Fo{d}/search.obj -c {d}/demsrch.c','search.log')
cmd=cmd.replace(' original-softpc-base-trace.lib ',' original-ccpu386.lib original-softpc-base-trace.lib ').replace(' core.lib ',' original-ccpu386.lib ').replace(' /nologo ',f' /nologo {d}/search.obj ')
(d/'link.rsp').write_text(cmd)
run(['link.exe','@'+str(d/'link.rsp')],'link.log')
print('linked', (d/'ntvdm.exe').stat().st_size)
