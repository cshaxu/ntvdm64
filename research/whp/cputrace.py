from pathlib import Path
import subprocess
d=Path('pass6')
b=(d/'whp_cpu.c').read_text()
b=b.replace('#define CHECK(x) do {if(!(x))return STATUS_UNSUCCESSFUL;', '''extern void whp_boot_trace(const char *,ULONG_PTR);
static int n;
#define CHECK(x) do {if(!(x)){whp_boot_trace("WHP check",__LINE__);return STATUS_UNSUCCESSFUL;}''')
b=b.replace('    CHECK(SUCCEEDED(WHvRunVirtualProcessor','    if(n<100)whp_boot_trace("enter",(c->SegCs<<16)|c->Eip);\n    CHECK(SUCCEEDED(WHvRunVirtualProcessor').replace('    if(ctx.ExitReason==WHvRunVpExitReasonX64InterruptWindow)', '''    if(n++<100){whp_boot_trace("exit",ctx.ExitReason);whp_boot_trace("at",(ctx.VpContext.Cs.Selector<<16)|ctx.VpContext.Rip);}
    if(ctx.ExitReason==WHvRunVpExitReasonX64InterruptWindow)''')
b=b.replace('    e->BopNumber=bytes[2];','    e->BopNumber=bytes[2];if(n<100){whp_boot_trace("BOP",bytes[2]);if(bytes[2]==80)whp_boot_trace("svc",*whp_physical((ULONG)off+3));}')
(d/'tracecpu.c').write_text(b)
(d/'tracecpu.rsp').write_text((d/'mon.rsp').read_text().splitlines()[0]+'\ntracecpu.c\n')
subprocess.run(['cl','@tracecpu.rsp'],cwd=d,check=True)
b=(d/'monitor.c').read_text()
b=b.replace('(*EventDispatch[VdmTib->EventInfo.Event])();','whp_boot_trace("dispatch",VdmTib->EventInfo.Event); (*EventDispatch[VdmTib->EventInfo.Event])();whp_boot_trace("continue",VdmTib->ContinueExecution);')
(d/'tracemon.c').write_text('extern void whp_boot_trace(const char *,unsigned __int64);\n'+b)
(d/'tracemon.rsp').write_text((d/'mon.rsp').read_text().replace('monitor.c','tracemon.c'))
subprocess.run(['cl','@tracemon.rsp'],cwd=d,check=True)
p=Path('linktest/debug.rsp')
p.write_text(p.read_text().replace(r'pass6\monitor.obj',r'pass6\tracemon.obj').replace('pass6\\whp_cpu.obj','pass6\\tracecpu.obj'))
subprocess.run(['link','@linktest/debug.rsp'],check=True)
