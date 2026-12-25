/* Actual nt_vdd/IOS/in/out objects; no guest, real ports or DLL unload. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <insignia.h>
#include <host_def.h>
#include <error.h>
#include <xt.h>
#include <ios.h>
#include <dma.h>
#include <nt_vdd.h>
enum { MVDM_HOST_HOST_TEST_TEST_VDD_DMA_ALL = VDD_DMA_ADDR | VDD_DMA_COUNT | VDD_DMA_PAGE | VDD_DMA_STATUS };
#include <nt_vddp.h>
#ifndef MVDM_VDD_EXPECT_HANDLER_BYTES
#define MVDM_VDD_EXPECT_HANDLER_BYTES 32
#endif
typedef char mvdm_host_host_test_handlers_abi[(sizeof(VDD_IO_HANDLERS)==MVDM_VDD_EXPECT_HANDLER_BYTES)?1:-1];
typedef char mvdm_host_host_test_other_abi[(sizeof(VDD_IO_PORTRANGE)==4 && sizeof(MEM_HOOK_DATA)==20 && sizeof(void *)==4)?1:-1];
extern half_word get_ms_bop_index(void (*)(void));
extern void free_MS_bop_index(half_word),ms_bop(void);
extern WORD GetVddAdapter(HANDLE),FreeVddAdapter(HANDLE);
extern HANDLE VddAdapter[NUMBER_SPARE_ADAPTERS],IrqLines[16];
static unsigned mvdm_host_host_test_checks,mvdm_host_host_test_failures,mvdm_host_host_test_callbacks,mvdm_host_host_test_read_calls,mvdm_host_host_test_write_calls,mvdm_host_host_test_bop_calls,mvdm_host_host_test_dma_access,mvdm_host_host_test_lock_calls,mvdm_host_host_test_lock_depth;
static BYTE mvdm_host_host_test_ah;
static CRITICAL_SECTION mvdm_host_host_test_ica;
static struct {DMA_ADAPT state;BYTE guard[sizeof(DMA_CNTRL)+32];} mvdm_host_host_test_dma_owned;
#define MVDM_HOST_HOST_TEST_CHECK(x) do{++mvdm_host_host_test_checks;if(!(x)){if(mvdm_host_host_test_failures<12)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);++mvdm_host_host_test_failures;}}while(0)
IU8 c_getAH(void){return mvdm_host_host_test_ah;}
IBOOL c_IOVirtualised(io_addr port,IU32 *value,LIN_ADDR offset,IU8 width)
{(void)port;(void)value;(void)offset;(void)width;return 0;}
void host_ica_lock(void){EnterCriticalSection(&mvdm_host_host_test_ica);++mvdm_host_host_test_lock_calls;++mvdm_host_host_test_lock_depth;}
void host_ica_unlock(void){MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_lock_depth==1);--mvdm_host_host_test_lock_depth;LeaveCriticalSection(&mvdm_host_host_test_ica);}
DMA_ADAPT *dmaGetAdaptor(void){++mvdm_host_host_test_dma_access;return &mvdm_host_host_test_dma_owned.state;}
int dma_request(half_word port,char *buffer,word length)
{(void)port;(void)buffer;(void)length;fputs("UNEXPECTED real DMA transfer\n",stderr);exit(90);}
void RcErrorDialogBox(UINT id, CHAR *first, CHAR *second)
{
    (void)first; (void)second;
    fprintf(stderr, "UNEXPECTED VDD error dialog id=%u\n", id);
    exit(91);
}
static VOID mvdm_host_host_test_read_byte(WORD port,BYTE *value){(void)port;++mvdm_host_host_test_callbacks;++mvdm_host_host_test_read_calls;*value=0x56;}
static VOID mvdm_host_host_test_write_byte(WORD port,BYTE value){(void)port;(void)value;++mvdm_host_host_test_callbacks;++mvdm_host_host_test_write_calls;}
static void mvdm_host_host_test_bop_callback(void){++mvdm_host_host_test_callbacks;++mvdm_host_host_test_bop_calls;}
static VDD_IO_HANDLERS mvdm_host_host_test_handlers={mvdm_host_host_test_read_byte,NULL,NULL,NULL,mvdm_host_host_test_write_byte,NULL,NULL,NULL};
static void mvdm_host_host_test_reset_io(void){io_init();memset(VddAdapter,0,sizeof(VddAdapter));}
static void mvdm_host_host_test_controls(void)
{
    HANDLE owner=GetModuleHandle(NULL);unsigned i,round,before;WORD reserved[3];BYTE value;VDD_DMA_INFO info;
    VDD_IO_PORTRANGE range={0x2e0,0x2e1};VDD_IO_HANDLERS invalid;
    for(round=0;round<8;++round){
        for(i=0;i<10;++i)MVDM_HOST_HOST_TEST_CHECK(get_ms_bop_index(mvdm_host_host_test_bop_callback)==i);
        MVDM_HOST_HOST_TEST_CHECK(get_ms_bop_index(mvdm_host_host_test_bop_callback)==0xff);before=mvdm_host_host_test_bop_calls;
        for(i=0;i<256;++i){mvdm_host_host_test_ah=(BYTE)i;ms_bop();}
        MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_bop_calls==before+10);
        for(i=0;i<10;++i)free_MS_bop_index((half_word)i);
        before=mvdm_host_host_test_bop_calls;for(i=0;i<256;++i){mvdm_host_host_test_ah=(BYTE)i;ms_bop();}MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_bop_calls==before);
    }
    mvdm_host_host_test_reset_io();
    for(i=0;i<NUMBER_SPARE_ADAPTERS;++i)MVDM_HOST_HOST_TEST_CHECK(GetVddAdapter((HANDLE)(UINT_PTR)(0x1000+i))==SPARE_ADAPTER1+i);
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(GetVddAdapter((HANDLE)0x2000)==0 && GetLastError()==ERROR_OUTOFMEMORY);
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(GetVddAdapter((HANDLE)0x1000)==0 && GetLastError()==ERROR_ALREADY_EXISTS);
    for(i=0;i<NUMBER_SPARE_ADAPTERS;++i){(void)FreeVddAdapter((HANDLE)(UINT_PTR)(0x1000+i));MVDM_HOST_HOST_TEST_CHECK(VddAdapter[i]==NULL);}
    MVDM_HOST_HOST_TEST_CHECK(VDDInstallIOHook(owner,1,&range,&mvdm_host_host_test_handlers));
    before=mvdm_host_host_test_callbacks;inb(range.First,&value);outb(range.Last,0x37);
    MVDM_HOST_HOST_TEST_CHECK(value==0x56 && mvdm_host_host_test_callbacks==before+2);
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(!VDDInstallIOHook(owner,1,&range,&mvdm_host_host_test_handlers) && GetLastError()==ERROR_ALREADY_EXISTS);
    invalid=mvdm_host_host_test_handlers;invalid.inb_handler=NULL;SetLastError(0);
    MVDM_HOST_HOST_TEST_CHECK(!VDDInstallIOHook((HANDLE)0x2000,1,&range,&invalid) && GetLastError()==ERROR_INVALID_ADDRESS);
    /* Public uninstall is tested separately against its full postcondition.
     * Explicit fixture reset here is not evidence that uninstall succeeded. */
    mvdm_host_host_test_reset_io();
    for(i=0;i<16;++i){
        WORD got=VDDReserveIrqLine(owner,(WORD)i);
        if(i==11 || i==12 || i==15){MVDM_HOST_HOST_TEST_CHECK(got==i);MVDM_HOST_HOST_TEST_CHECK(VDDReleaseIrqLine(owner,(WORD)i));}
        else MVDM_HOST_HOST_TEST_CHECK(got==0xffff);
    }
    for(i=0;i<3;++i)reserved[i]=VDDReserveIrqLine(owner,0xffff);
    MVDM_HOST_HOST_TEST_CHECK(reserved[0]==15 && reserved[1]==12 && reserved[2]==11);
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(VDDReserveIrqLine(owner,0xffff)==0xffff && GetLastError()==ERROR_INVALID_PARAMETER);
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(!VDDReleaseIrqLine((HANDLE)0x2000,15) && GetLastError()==ERROR_INVALID_PARAMETER);
    for(i=0;i<3;++i)MVDM_HOST_HOST_TEST_CHECK(VDDReleaseIrqLine(owner,reserved[i]));
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(VDDReserveIrqLine(NULL,11)==0xffff && GetLastError()==ERROR_INVALID_PARAMETER);
    MVDM_HOST_HOST_TEST_CHECK(VDDReserveIrqLine(owner,16)==0xffff);MVDM_HOST_HOST_TEST_CHECK(!VDDReleaseIrqLine(NULL,11));MVDM_HOST_HOST_TEST_CHECK(!VDDReleaseIrqLine(owner,16));
    memset(&mvdm_host_host_test_dma_owned,0,sizeof(mvdm_host_host_test_dma_owned));memset(mvdm_host_host_test_dma_owned.guard,0x5a,sizeof(mvdm_host_host_test_dma_owned.guard));
    for(i=0;i<8;++i){
        VDD_DMA_INFO returned;memset(&info,0,sizeof(info));info.addr=(WORD)(0x1230+i);info.count=(WORD)(0x3400+i);info.page=(WORD)(0x50+i);info.status=0x6a;
        MVDM_HOST_HOST_TEST_CHECK(VDDSetDMA(owner,(WORD)i,MVDM_HOST_HOST_TEST_TEST_VDD_DMA_ALL,&info));MVDM_HOST_HOST_TEST_CHECK(VDDQueryDMA(owner,(WORD)i,&returned));
        MVDM_HOST_HOST_TEST_CHECK(returned.addr==info.addr && returned.count==info.count && returned.page==info.page && returned.status==info.status);
    }
    for(i=0;i<sizeof(mvdm_host_host_test_dma_owned.guard);++i)MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_dma_owned.guard[i]==0x5a);
    before=mvdm_host_host_test_dma_access;SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(!VDDQueryDMA(owner,9,&info) && GetLastError()==ERROR_INVALID_ADDRESS);
    MVDM_HOST_HOST_TEST_CHECK(!VDDSetDMA(owner,0xffff,MVDM_HOST_HOST_TEST_TEST_VDD_DMA_ALL,&info));MVDM_HOST_HOST_TEST_CHECK(!VDDRequestDMA(owner,9,NULL,0));MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_dma_access==before);
}
static void mvdm_host_host_test_deinstall_contract(void)
{
    HANDLE owner=GetModuleHandle(NULL);unsigned index,i,before_read,before_write;BYTE value;
    VDD_IO_PORTRANGE range={0x2e0,0x2e0};
    for(index=0;index<NUMBER_SPARE_ADAPTERS;++index){
        mvdm_host_host_test_reset_io();
        for(i=0;i<index;++i)MVDM_HOST_HOST_TEST_CHECK(GetVddAdapter((HANDLE)(UINT_PTR)(0x1000+i))==SPARE_ADAPTER1+i);
        MVDM_HOST_HOST_TEST_CHECK(VDDInstallIOHook(owner,1,&range,&mvdm_host_host_test_handlers));inb(range.First,&value);MVDM_HOST_HOST_TEST_CHECK(value==0x56);
        before_read=mvdm_host_host_test_read_calls;before_write=mvdm_host_host_test_write_calls;VDDDeInstallIOHook(owner,1,&range);
        inb(range.First,&value);outb(range.First,0x39);
        printf("VDD_DEINSTALL index=%u adapter=%u value=%02x read_calls=%u write_calls=%u owner_released=%d\n",index,SPARE_ADAPTER1+index,value,mvdm_host_host_test_read_calls-before_read,mvdm_host_host_test_write_calls-before_write,VddAdapter[index]==NULL);
        MVDM_HOST_HOST_TEST_CHECK(value==0xff && mvdm_host_host_test_read_calls==before_read);MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_write_calls==before_write);MVDM_HOST_HOST_TEST_CHECK(VddAdapter[index]==NULL);
    }
    mvdm_host_host_test_reset_io();
}
static void mvdm_host_host_test_dma_boundary(void)
{
    HANDLE owner=GetModuleHandle(NULL);VDD_DMA_INFO info;DWORD result;unsigned before;BYTE saved[sizeof(mvdm_host_host_test_dma_owned.guard)];
    memset(&mvdm_host_host_test_dma_owned,0,sizeof(mvdm_host_host_test_dma_owned));memset(mvdm_host_host_test_dma_owned.guard,0x5a,sizeof(mvdm_host_host_test_dma_owned.guard));memcpy(saved,mvdm_host_host_test_dma_owned.guard,sizeof(saved));
    memset(&info,0,sizeof(info));info.addr=0x1234;info.count=0x5678;info.page=0x9a;info.status=0xbc;
    before=mvdm_host_host_test_dma_access;SetLastError(0);result=VDDRequestDMA(owner,8,NULL,0);
    printf("VDD_DMA_BOUNDARY operation=request result=%lu accesses=%u\n",result,mvdm_host_host_test_dma_access-before);
    MVDM_HOST_HOST_TEST_CHECK(result==0 && GetLastError()==ERROR_INVALID_ADDRESS);MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_dma_access==before);
    before=mvdm_host_host_test_dma_access;SetLastError(0);result=VDDQueryDMA(owner,8,&info);
    printf("VDD_DMA_BOUNDARY operation=query result=%lu accesses=%u\n",result,mvdm_host_host_test_dma_access-before);
    MVDM_HOST_HOST_TEST_CHECK(result==FALSE && GetLastError()==ERROR_INVALID_ADDRESS);MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_dma_access==before);
    /* Query may copy guard bytes into info. Reset the write payload so that
     * an out-of-bounds Set cannot appear harmless by writing them back. */
    memset(&info,0,sizeof(info));info.addr=0x1234;info.count=0x5678;info.page=0x9a;info.status=0xbc;
    before=mvdm_host_host_test_dma_access;SetLastError(0);result=VDDSetDMA(owner,8,MVDM_HOST_HOST_TEST_TEST_VDD_DMA_ALL,&info);
    printf("VDD_DMA_BOUNDARY operation=set result=%lu accesses=%u guard_changed=%d\n",result,mvdm_host_host_test_dma_access-before,memcmp(saved,mvdm_host_host_test_dma_owned.guard,sizeof(saved))!=0);
    MVDM_HOST_HOST_TEST_CHECK(result==FALSE && GetLastError()==ERROR_INVALID_ADDRESS);MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_dma_access==before);MVDM_HOST_HOST_TEST_CHECK(memcmp(saved,mvdm_host_host_test_dma_owned.guard,sizeof(saved))==0);
}
int main(int argc,char **argv)
{
    const char *mode=argc>1?argv[1]:"controls";InitializeCriticalSection(&mvdm_host_host_test_ica);
    if(strcmp(mode,"--deinstall-contract")==0)mvdm_host_host_test_deinstall_contract();else if(strcmp(mode,"--dma-boundary")==0)mvdm_host_host_test_dma_boundary();else mvdm_host_host_test_controls();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_lock_depth==0);DeleteCriticalSection(&mvdm_host_host_test_ica);
    printf("VDD_OBJECT_CONTRACT checks=%u failures=%u callbacks=%u locks=%u dma_accesses=%u mode=%s\n",mvdm_host_host_test_checks,mvdm_host_host_test_failures,mvdm_host_host_test_callbacks,mvdm_host_host_test_lock_calls,mvdm_host_host_test_dma_access,mode);
    return mvdm_host_host_test_failures?1:0;
}
