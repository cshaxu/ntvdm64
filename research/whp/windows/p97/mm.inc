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
