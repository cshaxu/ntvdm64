/* Controlled current DPMI buffer and state bodies. */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#define ASSERT(x) ((void)0)
#define SMALL_XLAT_BUFFER_SIZE 128
#define LARGE_XLAT_BUFFER_SIZE 8192
#define MAX_V86_ADDRESS 0x100000
typedef USHORT *PWORD16;
typedef struct { UCHAR Misc[28]; } VSAVEDSTATE;
static PUCHAR IntelBase, SmallXlatBuffer, LargeXlatBuffer, mvdm_host_dpmi32_test_mapped;
static ULONG LargeBufferInUseCount, selectorLimit;
static BOOL SmallBufferInUse;
static USHORT mvdm_host_dpmi32_test_regs[5];
static ULONG mvdm_host_dpmi32_test_esp;
#define getSS() mvdm_host_dpmi32_test_regs[0]
#define getDS() mvdm_host_dpmi32_test_regs[1]
#define getES() mvdm_host_dpmi32_test_regs[2]
#define getFS() mvdm_host_dpmi32_test_regs[3]
#define getGS() mvdm_host_dpmi32_test_regs[4]
#define getESP() mvdm_host_dpmi32_test_esp
#define setSS(v) (mvdm_host_dpmi32_test_regs[0]=(v))
#define setDS(v) (mvdm_host_dpmi32_test_regs[1]=(v))
#define setES(v) (mvdm_host_dpmi32_test_regs[2]=(v))
#define setFS(v) (mvdm_host_dpmi32_test_regs[3]=(v))
#define setGS(v) (mvdm_host_dpmi32_test_regs[4]=(v))
#define setESP(v) (mvdm_host_dpmi32_test_esp=(v))
#define DECLARE_LocalVdmContext
#define GET_SHADOW_SELECTOR_LIMIT(seg, limit) ((limit)=selectorLimit)
#define VDM_PM 1
static PUCHAR VdmMapFlat(USHORT seg, ULONG offset, BOOL pm)
{ (void)seg; (void)offset; return pm == VDM_PM ? mvdm_host_dpmi32_test_mapped : NULL; }
PUCHAR DpmiAllocateBuffer(USHORT);
VOID DpmiFreeBuffer(PUCHAR, USHORT);

#include "dpmi-buffer.inc"
#include "dpmi-state.inc"

static unsigned mvdm_host_dpmi32_test_checks;
#define MVDM_HOST_DPMI32_TEST_CHECK(x) do { ++mvdm_host_dpmi32_test_checks; if(!(x)) { printf("FAIL line=%d\n",__LINE__); return 1; } } while(0)
/* Exercise the actual INT 21 dispatch between simulated DOS and IRET. */
#define MAX_SUPPORTED_DOS_CALL 0x6d
#define PASS_CARRY_FLAG_16 3
static USHORT mvdm_host_dpmi32_test_ax, mvdm_host_dpmi32_test_stack_ds, mvdm_host_dpmi32_test_cs;
static ULONG mvdm_host_dpmi32_test_ip;
static BYTE mvdm_host_dpmi32_test_dl, mvdm_host_dpmi32_test_zf, mvdm_host_dpmi32_test_result_zf, mvdm_host_dpmi32_test_reads, mvdm_host_dpmi32_test_translated;
static void (*ApiXlatTable[MAX_SUPPORTED_DOS_CALL])(void);
static ULONG getSP(void) { return mvdm_host_dpmi32_test_esp; }
static void setSP(ULONG value) { mvdm_host_dpmi32_test_esp=value; }
#define GetSPRegister getSP
#define SetSPRegister setSP
#define getAH() (mvdm_host_dpmi32_test_ax >> 8)
#define getAX() mvdm_host_dpmi32_test_ax
#define getDL() mvdm_host_dpmi32_test_dl
#define getZF() (++mvdm_host_dpmi32_test_reads, mvdm_host_dpmi32_test_zf)
#define setZF(v) (mvdm_host_dpmi32_test_zf=(v))
#define getCS() mvdm_host_dpmi32_test_cs
#define getEIP() mvdm_host_dpmi32_test_ip
#define setCS(v) (mvdm_host_dpmi32_test_cs=(v))
#define setEIP(v) (mvdm_host_dpmi32_test_ip=(v))
#define Sim32GetVDMPointer(seg, size, pm) ((PUCHAR)&mvdm_host_dpmi32_test_stack_ds)
static void mvdm_host_dpmi32_test_dos_return(void) {
    mvdm_host_dpmi32_test_ax=0; mvdm_host_dpmi32_test_dl=0; /* DOS may replace the input registers. */
    mvdm_host_dpmi32_test_zf=mvdm_host_dpmi32_test_result_zf;
}
static void ReturnDSSI(void) { ++mvdm_host_dpmi32_test_translated; mvdm_host_dpmi32_test_dos_return(); setDS(0x33); }
static void SimulateIret(int how) { assert(how==PASS_CARRY_FLAG_16); mvdm_host_dpmi32_test_zf=!mvdm_host_dpmi32_test_result_zf; }
#include "dpmi-int21.inc"

static int mvdm_host_dpmi32_test_check_dispatch(void) {
    static const USHORT requests[]={0x0600,0x06ff,0x0c06,0x0c07,0x6300,0x6301,0x4200};
    unsigned i, j;
    for(i=0;i<sizeof requests/sizeof requests[0];++i) for(j=0;j<4;++j) {
        BOOL input = (requests[i] < 0x0700 || requests[i] == 0x0c06) && (j & 1);
        mvdm_host_dpmi32_test_ax=requests[i]; mvdm_host_dpmi32_test_dl=(j&1)?0xff:0; mvdm_host_dpmi32_test_result_zf=j>>1;
        mvdm_host_dpmi32_test_reads=mvdm_host_dpmi32_test_translated=0;
        mvdm_host_dpmi32_test_esp=0; mvdm_host_dpmi32_test_stack_ds=0x23;
        ApiXlatTable[getAH()]=mvdm_host_dpmi32_test_dos_return;
        DpmiXlatInt21Call();
        MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_esp==2 && mvdm_host_dpmi32_test_zf==(input ? mvdm_host_dpmi32_test_result_zf : !mvdm_host_dpmi32_test_result_zf));
        MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_translated==(requests[i]==0x6300) && getDS()==(mvdm_host_dpmi32_test_translated ? 0x33 : mvdm_host_dpmi32_test_stack_ds));
        MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_reads==input);
    }
    return 0;
}

/* High-memory DS:DX packets. Simulate only the DOS call and mode boundaries. */
#undef Sim32GetVDMPointer
#define Sim32GetVDMPointer(seg, size, pm) mvdm_host_dpmi32_test_mapped
static USHORT mvdm_host_dpmi32_test_packet_dx, mvdm_host_dpmi32_test_packet_fn;
static unsigned mvdm_host_dpmi32_test_forwarded, mvdm_host_dpmi32_test_tracks, mvdm_host_dpmi32_test_calls, mvdm_host_dpmi32_test_expected_size;
static int mvdm_host_dpmi32_test_copy_mismatch;
#define getCL() mvdm_host_dpmi32_test_packet_fn
#define getDX() mvdm_host_dpmi32_test_packet_dx
#define setDX(x) (mvdm_host_dpmi32_test_packet_dx=(x))
static ULONG mvdm_host_dpmi32_test_packet_offset(void) { return mvdm_host_dpmi32_test_packet_dx; }
#define GetDXRegister mvdm_host_dpmi32_test_packet_offset
static void NoTranslation(void) { ++mvdm_host_dpmi32_test_forwarded; }
static void IoctlReadWriteTrack(void) { ++mvdm_host_dpmi32_test_tracks; }
static void DpmiSwitchToRealMode(void) {}
static void DpmiSwitchToProtectedMode(void) {}
#define DPMI_FLAT_TO_SEGMENTED(ptr, seg, off) do { \
    *(seg)=(USHORT)(((ptr)-IntelBase)>>4); *(off)=(USHORT)(((ptr)-IntelBase)&15); \
} while(0)
static void mvdm_host_dpmi32_test_packet_dos(void)
{
    PUCHAR packet=IntelBase+((ULONG)getDS()<<4)+getDX();
    ++mvdm_host_dpmi32_test_calls;
    if(packet!=SmallXlatBuffer || !SmallBufferInUse) { mvdm_host_dpmi32_test_copy_mismatch=1; return; }
    /* Make a one-byte overrun in either copy direction observable. */
    if(memcmp(packet,mvdm_host_dpmi32_test_mapped+7,mvdm_host_dpmi32_test_expected_size) || packet[mvdm_host_dpmi32_test_expected_size]!=0xa5) mvdm_host_dpmi32_test_copy_mismatch=1;
    memset(packet,0x5a,SMALL_XLAT_BUFFER_SIZE);
}
#define DPMI_EXEC_INT(n) mvdm_host_dpmi32_test_packet_dos()
#include "dpmi-ioctl.inc"

static int mvdm_host_dpmi32_test_check_packets(PUCHAR high)
{
    mvdm_host_dpmi32_test_mapped=high;
    for(mvdm_host_dpmi32_test_packet_fn=0; mvdm_host_dpmi32_test_packet_fn<256; ++mvdm_host_dpmi32_test_packet_fn) {
        unsigned size=0, i;
        unsigned track=mvdm_host_dpmi32_test_packet_fn==0x41 || mvdm_host_dpmi32_test_packet_fn==0x61;
        switch(mvdm_host_dpmi32_test_packet_fn) {
        case 0x40: size=40; break; /* no track layout entries */
        case 0x42: case 0x62: size=5; break;
        case 0x46: case 0x66: size=2+4+11+8; break;
        case 0x47: case 0x67: size=2; break;
        case 0x60: size=38; break;
        case 0x68: size=4; break;
        }
        mvdm_host_dpmi32_test_forwarded=mvdm_host_dpmi32_test_tracks=mvdm_host_dpmi32_test_calls=0;
        setDS(0x23); mvdm_host_dpmi32_test_packet_dx=7;
        memset(high,0,SMALL_XLAT_BUFFER_SIZE+8);
        mvdm_host_dpmi32_test_expected_size=size;
        memset(SmallXlatBuffer,0xa5,SMALL_XLAT_BUFFER_SIZE);
        IOCTLBlockDevs();
        MVDM_HOST_DPMI32_TEST_CHECK(!mvdm_host_dpmi32_test_copy_mismatch && mvdm_host_dpmi32_test_forwarded==(!size && !track) && mvdm_host_dpmi32_test_tracks==track && mvdm_host_dpmi32_test_calls==!!size);
        MVDM_HOST_DPMI32_TEST_CHECK(getDS()==0x23 && mvdm_host_dpmi32_test_packet_dx==7 && !SmallBufferInUse && !LargeBufferInUseCount);
        for(i=0;i<SMALL_XLAT_BUFFER_SIZE+8;++i)
            MVDM_HOST_DPMI32_TEST_CHECK(high[i]==(i>=7 && i<7+size ? 0x5a : 0));
    }
    return 0;
}

int main(void) {
    PUCHAR a,b,c,high;
    USHORT length;
    unsigned i,j;
    union { ULONG align; VSAVEDSTATE value; } saved[16];
    MVDM_HOST_DPMI32_TEST_CHECK(sizeof(void*)==4);
    MVDM_HOST_DPMI32_TEST_CHECK(!mvdm_host_dpmi32_test_check_dispatch());
    MVDM_HOST_DPMI32_TEST_CHECK(sizeof(SAVEDCONTEXT)<sizeof(VSAVEDSTATE));
    IntelBase=calloc(1,0x200000);
    MVDM_HOST_DPMI32_TEST_CHECK(IntelBase!=NULL);
    SmallXlatBuffer=IntelBase+0x1000; LargeXlatBuffer=IntelBase+0x2000;
    high=IntelBase+0x110000;
    MVDM_HOST_DPMI32_TEST_CHECK(!mvdm_host_dpmi32_test_check_packets(high));
    for(i=0;i<8192;i++) high[i]=(UCHAR)(i*17);
    a=DpmiMapAndCopyBuffer(IntelBase+0x9000,128);
    MVDM_HOST_DPMI32_TEST_CHECK(a==IntelBase+0x9000 && !SmallBufferInUse && !LargeBufferInUseCount);
    DpmiUnmapAndCopyBuffer(a,a,128);
    a=DpmiMapAndCopyBuffer(high,128);
    MVDM_HOST_DPMI32_TEST_CHECK(a==SmallXlatBuffer && SmallBufferInUse && !memcmp(a,high,128));
    b=DpmiAllocateBuffer(128); MVDM_HOST_DPMI32_TEST_CHECK(b==LargeXlatBuffer && LargeBufferInUseCount==128);
    c=DpmiAllocateBuffer(4096); MVDM_HOST_DPMI32_TEST_CHECK(c==LargeXlatBuffer+128 && LargeBufferInUseCount==4224);
    DpmiFreeBuffer(c,4096); DpmiFreeBuffer(b,128);
    MVDM_HOST_DPMI32_TEST_CHECK(LargeBufferInUseCount==0);
    a[7]=0x81; DpmiUnmapAndCopyBuffer(high,a,128);
    MVDM_HOST_DPMI32_TEST_CHECK(high[7]==0x81 && !SmallBufferInUse);
    a=DpmiMapAndCopyBuffer(high,4096);
    MVDM_HOST_DPMI32_TEST_CHECK(a==LargeXlatBuffer && !memcmp(a,high,4096));
    DpmiFreeBuffer(a,4096); MVDM_HOST_DPMI32_TEST_CHECK(!LargeBufferInUseCount);
    a=DpmiAllocateBuffer(8192); MVDM_HOST_DPMI32_TEST_CHECK(a==LargeXlatBuffer && LargeBufferInUseCount==8192);
    b=DpmiAllocateBuffer(128); MVDM_HOST_DPMI32_TEST_CHECK(b==SmallXlatBuffer);
    c=DpmiAllocateBuffer(1); MVDM_HOST_DPMI32_TEST_CHECK(c==(PUCHAR)0xf00df00d);
    DpmiFreeAllBuffers(); MVDM_HOST_DPMI32_TEST_CHECK(!SmallBufferInUse && !LargeBufferInUseCount);
    MVDM_HOST_DPMI32_TEST_CHECK(DpmiCalcFcbLength((PUCHAR)"x")==0x25);
    MVDM_HOST_DPMI32_TEST_CHECK(DpmiCalcFcbLength((PUCHAR)"\xff")==0x2c);
    mvdm_host_dpmi32_test_mapped=high; selectorLimit=255; memset(high,0,256); memcpy(high,"ABC",3);
    a=DpmiMapString(8,0,&length);
    MVDM_HOST_DPMI32_TEST_CHECK(length==8 && !memcmp(a,high,length));
    DpmiFreeBuffer(a,length); MVDM_HOST_DPMI32_TEST_CHECK(!SmallBufferInUse);
    a=DpmiMapAndCopyBuffer(IntelBase+MAX_V86_ADDRESS-128,128);
    MVDM_HOST_DPMI32_TEST_CHECK(a==SmallXlatBuffer); DpmiFreeBuffer(a,128);
    for(i=0;i<16;i++) {
        for(j=0;j<5;j++) mvdm_host_dpmi32_test_regs[j]=(USHORT)(i*8+j);
        mvdm_host_dpmi32_test_esp=0x12340000+i;
        DpmiSaveSegmentsAndStack(&saved[i].value);
    }
    for(i=16;i--;) {
        memset(mvdm_host_dpmi32_test_regs,0xff,sizeof mvdm_host_dpmi32_test_regs); mvdm_host_dpmi32_test_esp=0;
        MVDM_HOST_DPMI32_TEST_CHECK(DpmiRestoreSegmentsAndStack()==&saved[i].value);
        MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_esp==0x12340000+i);
        for(j=0;j<5;j++) MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_regs[j]==i*8+j);
    }
    MVDM_HOST_DPMI32_TEST_CHECK(StateStack==NULL);
    free(IntelBase);
    printf("PASS %u controlled original buffer/state checks; exhaustion sentinel retained\n", mvdm_host_dpmi32_test_checks);
    return 0;
}
