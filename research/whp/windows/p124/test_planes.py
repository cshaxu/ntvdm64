"""Check the real CPU40 budget callback at instruction and page boundaries."""
from pathlib import Path
import subprocess, os
body=Path('../../src/ntvdm-exe/cpu/video.c').read_text().split('#include "cpu.h"')[1]
unit=r"""
#include <windows.h>
#include <assert.h>
static unsigned cpu_interrupt_map,events,flags;
#define c_cpu_q_ev_get_count() events
#define GET_TF() (flags&0x100)
#define GET_RF() (flags&0x10000)
""" + body + r"""
int main(void)
{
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
    cpu_interrupt_map=1; assert(!ntvdm_exe_cpu_batch(&n,base));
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
    base[0]=0xcd; assert(!ntvdm_exe_cpu_batch(&n,base));
    VirtualFree(base,0,MEM_RELEASE);
}
"""
Path('planes.c').write_text(unit)
env={**os.environ,'TEMP':str(Path.cwd()),'TMP':str(Path.cwd())}
subprocess.run(['cl.exe','/nologo','/O2','planes.c'],env=env,check=True)
subprocess.run([str(Path('planes.exe').resolve())],env=env,check=True)
