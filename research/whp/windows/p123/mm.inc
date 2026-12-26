#include <WinHvEmulation.h>
#pragma comment(lib,"WinHvEmulation.lib")
static WHV_EMULATOR_HANDLE em;
extern IU8 phy_r8(IU32);
extern void phy_w8(IU32,IU8);
static HRESULT CALLBACK mm(void *c,WHV_EMULATOR_MEMORY_ACCESS_INFO *a){
 if(a->GpaAddress>=Length_of_M_area){
   if(!a->Direction)memset(a->Data,255,a->AccessSize);
   return S_OK;
 }
 if(a->GpaAddress+a->AccessSize>Length_of_M_area)return E_FAIL;
 for(unsigned i=0;i<a->AccessSize;i++){
  IU32 addr=(IU32)a->GpaAddress+i;
  if(a->Direction)phy_w8(addr,a->Data[i]);else a->Data[i]=phy_r8(addr);
 }
 return S_OK;
}
static HRESULT CALLBACK ioemu(void *c,WHV_EMULATOR_IO_ACCESS_INFO *a){
 IU32 port=a->Port,n=a->AccessSize,x=a->Data;
 if(a->Direction){if(n==1)OUT8(port,x);else if(n==2)OUT16(port,x);else OUT32(port,x);}
 else {if(n==1)IN8(&x,port);else if(n==2)IN16(&x,port);else IN32(&x,port);a->Data=x;}
 return S_OK;
}
static HRESULT CALLBACK gr(void *c,const WHV_REGISTER_NAME *n,UINT32 len,WHV_REGISTER_VALUE *v){return WHvGetVirtualProcessorRegisters(hv,0,n,len,v);}
static HRESULT CALLBACK sr(void *c,const WHV_REGISTER_NAME *n,UINT32 len,const WHV_REGISTER_VALUE *v){return WHvSetVirtualProcessorRegisters(hv,0,n,len,v);}
static HRESULT CALLBACK tr(void *c,UINT64 va,WHV_TRANSLATE_GVA_FLAGS f,WHV_TRANSLATE_GVA_RESULT_CODE *rc,UINT64 *pa){
 WHV_TRANSLATE_GVA_RESULT z={0};HRESULT hr=WHvTranslateGva(hv,0,va,f,&z,pa);*rc=z.ResultCode;
 if(*rc==WHvTranslateGvaResultGpaUnmapped&&((*pa>=0xa0000&&*pa<0xc0000)||*pa>=Length_of_M_area))*rc=WHvTranslateGvaResultSuccess;
 return hr;
}
static void initmm(void){
 WHV_EMULATOR_CALLBACKS cb={sizeof(cb),0,ioemu,mm,gr,sr,tr};
 if(!em)H(WHvEmulatorCreateEmulator(&cb,&em));
}

/* Bounded forward LODSD / STOSB / LOOP, starting at the faulting store.
 * Preserve EFLAGS. Let the VP handle segment/page crossings or other loops. */
static unsigned plane_groups,plane_bytes;
static unsigned miss[9];
static BOOL fast_plane(WHV_RUN_VP_EXIT_CONTEXT *e,WHV_REGISTER_VALUE *v){
 WHV_MEMORY_ACCESS_CONTEXT *mem=&e->MemoryAccess;
 unsigned wide=v[11].Segment.Default;
 unsigned mask=wide?~0u:0xffff,ip=(unsigned)v[8].Reg64,prefix=wide?1:2;
 unsigned count=(unsigned)v[1].Reg64&mask,si=(unsigned)v[6].Reg64&mask,di=(unsigned)v[7].Reg64&mask;
 WHV_X64_SEGMENT_REGISTER *ds=&v[13].Segment,*es=&v[10].Segment;
 if(count<2||ip<prefix||v[11].Segment.Limit<3||ip>v[11].Segment.Limit-3||(!wide&&ip>0xfffc)||
    !ds->Present||!es->Present||(ds->SegmentType&12)||(es->SegmentType&12)||!(es->SegmentType&2)||
    (v[9].Reg64&0x70500)||di>es->Limit||si>ds->Limit||
    (mem->AccessInfo.GvaValid&&(UINT32)(es->Base+di)!=mem->Gva)||e->VpContext.ExecutionState.InterruptShadow){++miss[0];return 0;}
 UINT32 pc=(UINT32)v[11].Segment.Base+ip,src=(UINT32)ds->Base+si;
 if((pc&4095)<prefix||(pc&4095)>4093){++miss[1];return 0;}
 WHV_TRANSLATE_GVA_RESULT tr;UINT64 code,ram;
 if(FAILED(WHvTranslateGva(hv,0,pc,WHvTranslateGvaFlagValidateExecute,&tr,&code))||
    tr.ResultCode||(wrap&&code>=0x100000&&code<0x110000)||code<prefix||code+3>Length_of_M_area){++miss[2];return 0;}
 const BYTE *op=CCPU_M+code;
 if(op[0]!=0xaa||op[1]!=0xe2||op[2]!=256-(3+prefix)||op[-1]!=0xad||(!wide&&op[-2]!=0x66)){++miss[3];return 0;}
 /* WHP often omits GVA on a real VGA store. Check the live ES:DI
    translation against the actual GPA instead of assuming a flat mapping. */
 if(!mem->AccessInfo.GvaValid){
  UINT64 mapped;
  if(FAILED(WHvTranslateGva(hv,0,(UINT32)(es->Base+di),WHvTranslateGvaFlagValidateWrite,&tr,&mapped))||
    tr.ResultCode||mapped!=mem->Gpa){++miss[5];return 0;}
 }
 if((src&4095)>4092||FAILED(WHvTranslateGva(hv,0,src,WHvTranslateGvaFlagValidateRead|WHvTranslateGvaFlagSetPageTableBits,&tr,&ram))||
    tr.ResultCode||ram+4>Length_of_M_area||(wrap&&ram>=0x100000&&ram<0x110000)||(ram>=0xa0000&&ram<0xc0000)){++miss[4];return 0;}
 unsigned n=0,ax=(unsigned)v[0].Reg64;
 unsigned avail=4096-(unsigned)(mem->Gpa&4095),end=4096-(src&4095);
 while(1){
   phy_w8((IU32)mem->Gpa+n,(IU8)ax);++n;
   if(n==count||n>=64||n==avail||cpu_interrupt_map||n*4>end||
      n>es->Limit-di||n>mask-di||n*4-1>ds->Limit-si||n*4-1>mask-si)break;
   memcpy(&ax,CCPU_M+ram+4*(n-1),4);
 }
 v[0].Reg64=ax;
 v[1].Reg64=(v[1].Reg64&~mask)|(count-n);
 v[6].Reg64=(v[6].Reg64&~mask)|((si+4*(n-1))&mask);
 v[7].Reg64=(v[7].Reg64&~mask)|((di+n)&mask);
 v[8].Reg64=n==count?ip+3:ip-prefix;
 ++plane_groups;plane_bytes+=n;return 1;
}
