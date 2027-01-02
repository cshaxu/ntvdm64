"""Check the real CPU40 budget callback at instruction and page boundaries."""
from pathlib import Path
import subprocess, os
body=Path('../../src/ntvdm-exe/cpu/video.c').read_text().split('#include "cpu.h"')[1]
header=Path('../../src/ntvdm-exe/cpu/cpu.h').read_text()
helpers=header[header.index('enum { NTVDM_EXE_IRQ'):header.index('int ntvdm_exe_cpu_batch')]
state=Path('../../src/ntvdm-exe/cpu/state.c').read_text()
start=state.index('    if (GET_PE()) {',state.index('void ntvdm_exe_cpu_push('))
idt=state[start:state.index('    v[NTVDM_EXE_R_GDT]',start)]
unit=r"""
#include <windows.h>
#include <assert.h>
static unsigned cpu_interrupt_map,events,flags,dx;
typedef unsigned short IU16;
#define GET_IF() (flags&0x200)
#define GET_EDX() dx
#define c_cpu_q_ev_get_count() events
#define GET_TF() (flags&0x100)
#define GET_RF() (flags&0x10000)
""" + helpers + body + r"""
#include <WinHvPlatform.h>
enum { NTVDM_EXE_R_IDT, NTVDM_EXE_R_CR0 };
#define GET_PE() pe
#define GET_IDT_BASE() 0x123400
#define GET_IDT_LIMIT() 2047
static void push_idt(WHV_REGISTER_VALUE *v, int pe) {
""" + idt + r"""
}
int main(void)
{
    WHV_REGISTER_VALUE v[2]={0};
    push_idt(v,0);
    assert(v[0].Table.Base==0 && v[0].Table.Limit==1023);
    v[1].Reg32=16;
    v[0].Table.Base=0x8888; v[0].Table.Limit=511;
    push_idt(v,0);
    assert(v[0].Table.Base==0x8888 && v[0].Table.Limit==511);
    push_idt(v,1);
    assert(v[0].Table.Base==0x123400 && v[0].Table.Limit==2047);
    v[1].Reg32=17;
    push_idt(v,0);
    assert(v[0].Table.Base==0 && v[0].Table.Limit==1023);
    BYTE *base=VirtualAlloc(NULL,8192,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    assert(base);
    DWORD previous;
    assert(VirtualProtect(base+4096,4096,PAGE_NOACCESS,&previous));
    long n=-1;
    assert(ntvdm_exe_cpu_batch(&n,NULL));
    assert(!ntvdm_exe_cpu_batch(&n,NULL));
    base[0]=0xaa;
    n=-1024;
    for (int i=0;i<1024;i++) assert(ntvdm_exe_cpu_batch(&n,base));
    assert(!ntvdm_exe_cpu_batch(&n,base));
    n=100;
    cpu_interrupt_map=1;
    assert(ntvdm_exe_cpu_batch(&n,base) && cpu_interrupt_map==1);
    flags=0x200; assert(!ntvdm_exe_cpu_batch(&n,base));
    flags=0; cpu_interrupt_map|=1<<15;
    assert(!ntvdm_exe_cpu_batch(&n,base));
    cpu_interrupt_map=0; events=1; assert(!ntvdm_exe_cpu_batch(&n,base));
    events=0; flags=0x100; assert(!ntvdm_exe_cpu_batch(&n,base));
    flags=0x10000; assert(!ntvdm_exe_cpu_batch(&n,base));
    flags=0;
    base[4095]=0x66;
    assert(!ntvdm_exe_cpu_batch(&n,base+4095));
    assert(!ntvdm_exe_cpu_batch(&n,NULL));
    base[0]=0x66; base[1]=0xad; assert(ntvdm_exe_cpu_batch(&n,base));
    base[1]=0x90; assert(!ntvdm_exe_cpu_batch(&n,base));
    base[0]=0xf3; base[1]=0xaf; assert(ntvdm_exe_cpu_batch(&n,base));
    base[0]=0xe4; base[1]=0x84; assert(ntvdm_exe_cpu_batch(&n,base));
    base[1]=0x21; assert(!ntvdm_exe_cpu_batch(&n,base));
    base[0]=0xee; dx=0x3ce; assert(ntvdm_exe_cpu_batch(&n,base));
    dx=0x21; assert(!ntvdm_exe_cpu_batch(&n,base));
    base[0]=0x83; base[1]=0xc0; assert(ntvdm_exe_cpu_batch(&n,base));
    base[1]=0; assert(!ntvdm_exe_cpu_batch(&n,base));
    base[0]=0xcd; assert(!ntvdm_exe_cpu_batch(&n,base));
    VirtualFree(base,0,MEM_RELEASE);
}
"""
Path('planes.c').write_text(unit)
env={**os.environ,'TEMP':str(Path.cwd()),'TMP':str(Path.cwd())}
subprocess.run(['cl.exe','/nologo','/O2','planes.c'],env=env,check=True)
subprocess.run([str(Path('planes.exe').resolve())],env=env,check=True)
