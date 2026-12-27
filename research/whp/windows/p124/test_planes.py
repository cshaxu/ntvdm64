from pathlib import Path
import subprocess,os
cpu=Path('../../src/ntvdm-exe/cpu')
source=(cpu/'video.c').read_text()
types=(cpu/'cpu.h').read_text()
unit=r'''
#include <windows.h>
#include <WinHvPlatform.h>
#include <assert.h>
#include <stdio.h>
typedef UINT32 IU32;
typedef UINT8 IU8;
static int ntvdm_exe_cpu_wrap,NTVDM_EXE_VP,deny;
static unsigned cpu_interrupt_map;
static BYTE CCPU_M[0x150000];
#define Length_of_M_area (sizeof CCPU_M)
static unsigned writes;
static void phy_w8(IU32 a,IU8 b){assert(a>=0xa0000&&a<0xc0000);CCPU_M[a]=b;writes++;}
static HRESULT translate(int p, int vp,UINT64 addr,UINT32 flags,WHV_TRANSLATE_GVA_RESULT *out, UINT64 *phys){
 *phys=addr;out->ResultCode=(deny&&addr>=0x10000)?WHvTranslateGvaResultPageNotPresent:WHvTranslateGvaResultSuccess;return S_OK;
}
#define WHvTranslateGva translate
''' + types[types.index('enum {'):types.index('extern lib_win32')] + source[source.index('static BOOL ntvdm_exe_cpu_translated'):source.index('void ntvdm_exe_cpu_video')] + r'''
int main(void){
  unsigned checks=0;
  for(unsigned wide=0;wide<2;wide++)for(unsigned n=0;n<17;n++){
    WHV_RUN_VP_EXIT_CONTEXT e={0};WHV_REGISTER_VALUE v[23]={0};
    UINT32 high=wide?0:0xabcd0000;
    v[11].Segment.Default=wide;v[11].Segment.Limit=65535;
    v[13].Segment.Attributes=v[10].Segment.Attributes=0x93;
    v[13].Segment.Base=0x10000;v[10].Segment.Base=0xa0000;
    v[13].Segment.Limit=v[10].Segment.Limit=65535;
    v[8].Reg64=32;v[9].Reg64=0x202;
    unsigned char insn[]={0x66,0xad,0xaa,0xe2,(unsigned char)(wide?0xfc:0xfb)};
    memcpy(CCPU_M+30,insn,5);
    unsigned count=n==1?129:12,si=n==2?4088:0,di=n==3?4094:0,len=0;
    writes=0;deny=0;
    v[1].Reg64=high|count;v[6].Reg64=high|si;v[7].Reg64=high|di;v[0].Reg64=0x41424344;
    e.MemoryAccess.Gpa=e.MemoryAccess.Gva=0xa0000+di;
    memset(CCPU_M+0xa0000,0xcc,8192);
    for(unsigned i=0;i<128;i++)CCPU_M[0x10000+si+i*4]=(BYTE)(i+1);
    switch(n){
     case 0:len=count;break;
     case 1:len=64;break;
     case 2:len=3;break;
     case 3:len=2;break;
     case 4:v[13].Segment.Limit=7;len=3;break;
     case 5:v[10].Segment.Limit=2;len=3;break;
     case 6:v[9].Reg64|=0x400;break;
     case 7:v[9].Reg64|=0x100;break;
     case 8:v[9].Reg64|=0x20000;break;
     case 9:CCPU_M[34]^=1;break;
     case 10:e.MemoryAccess.AccessInfo.GvaValid=1;e.MemoryAccess.Gva++;break;
     case 11:e.VpContext.ExecutionState.InterruptShadow=1;break;
     case 12:deny=1;break;
     case 13:v[10].Segment.SegmentType=1;break;
     case 14:v[1].Reg64=high|1;break;
     case 15:e.MemoryAccess.Gpa++;break;
     case 16:e.MemoryAccess.AccessInfo.GvaValid=1;len=count;break;
    }
    WHV_REGISTER_VALUE before[23];memcpy(before,v,sizeof v);
    assert(ntvdm_exe_cpu_plane(&e,v)==!!len);assert(writes==len);
    if(!len)assert(!memcmp(v,before,sizeof v));
    else{
     assert(v[0].Reg64==len-1);
     assert(v[1].Reg64==(high|(count-len)));assert(v[6].Reg64==(high|(si+4*(len-1))));
     assert(v[7].Reg64==(high|(di+len)));assert(v[8].Reg64==(len==count?35:wide?31:30));assert(v[9].Reg64==0x202);
     for(unsigned i=0;i<len;i++)assert(CCPU_M[0xa0000+di+i]==(i?(BYTE)i:0x44));
    }
    assert(CCPU_M[0xa0000+di+len]==0xcc);
    checks++;
  }
  printf("%u plane assertions groups passed\n",checks);
}
'''
Path('planes.c').write_text(unit)
env={**os.environ,'TEMP':str(Path.cwd()),'TMP':str(Path.cwd())}
subprocess.run(['cl.exe','/nologo','/O2','planes.c'],env=env,check=True)
subprocess.run([str(Path('planes.exe').resolve())],env=env,check=True)
