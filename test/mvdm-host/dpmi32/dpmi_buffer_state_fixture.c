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
static PUCHAR IntelBase, SmallXlatBuffer, LargeXlatBuffer, mapped;
static ULONG LargeBufferInUseCount, selectorLimit;
static BOOL SmallBufferInUse;
static USHORT regs[5];
static ULONG esp;
#define getSS() regs[0]
#define getDS() regs[1]
#define getES() regs[2]
#define getFS() regs[3]
#define getGS() regs[4]
#define getESP() esp
#define setSS(v) (regs[0]=(v))
#define setDS(v) (regs[1]=(v))
#define setES(v) (regs[2]=(v))
#define setFS(v) (regs[3]=(v))
#define setGS(v) (regs[4]=(v))
#define setESP(v) (esp=(v))
#define DECLARE_LocalVdmContext
#define GET_SHADOW_SELECTOR_LIMIT(seg, limit) ((limit)=selectorLimit)
#define VDM_PM 1
static PUCHAR VdmMapFlat(USHORT seg, ULONG offset, BOOL pm)
{ (void)seg; (void)offset; return pm == VDM_PM ? mapped : NULL; }
PUCHAR DpmiAllocateBuffer(USHORT);
VOID DpmiFreeBuffer(PUCHAR, USHORT);

#include "dpmi-buffer.inc"
#include "dpmi-state.inc"

static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { printf("FAIL line=%d\n",__LINE__); return 1; } } while(0)
/* Exercise the actual INT 21 dispatch between simulated DOS and IRET. */
#define MAX_SUPPORTED_DOS_CALL 0x6d
#define PASS_CARRY_FLAG_16 3
static USHORT ax, stack_ds, cs;
static ULONG ip;
static BYTE dl, zf, result_zf, reads, translated;
static void (*ApiXlatTable[MAX_SUPPORTED_DOS_CALL])(void);
static ULONG getSP(void) { return esp; }
static void setSP(ULONG value) { esp=value; }
#define GetSPRegister getSP
#define SetSPRegister setSP
#define getAH() (ax >> 8)
#define getAX() ax
#define getDL() dl
#define getZF() (++reads, zf)
#define setZF(v) (zf=(v))
#define getCS() cs
#define getEIP() ip
#define setCS(v) (cs=(v))
#define setEIP(v) (ip=(v))
#define Sim32GetVDMPointer(seg, size, pm) ((PUCHAR)&stack_ds)
static void dos_return(void) {
    ax=0; dl=0; /* DOS may replace the input registers. */
    zf=result_zf;
}
static void ReturnDSSI(void) { ++translated; dos_return(); setDS(0x33); }
static void SimulateIret(int how) { assert(how==PASS_CARRY_FLAG_16); zf=!result_zf; }
#include "dpmi-int21.inc"

static int check_dispatch(void) {
    static const USHORT requests[]={0x0600,0x06ff,0x0c06,0x0c07,0x6300,0x6301,0x4200};
    unsigned i, j;
    for(i=0;i<sizeof requests/sizeof requests[0];++i) for(j=0;j<4;++j) {
        BOOL input = (requests[i] < 0x0700 || requests[i] == 0x0c06) && (j & 1);
        ax=requests[i]; dl=(j&1)?0xff:0; result_zf=j>>1;
        reads=translated=0;
        esp=0; stack_ds=0x23;
        ApiXlatTable[getAH()]=dos_return;
        DpmiXlatInt21Call();
        CHECK(esp==2 && zf==(input ? result_zf : !result_zf));
        CHECK(translated==(requests[i]==0x6300) && getDS()==(translated ? 0x33 : stack_ds));
        CHECK(reads==input);
    }
    return 0;
}

/* High-memory DS:DX packets. Simulate only the DOS call and mode boundaries. */
#undef Sim32GetVDMPointer
#define Sim32GetVDMPointer(seg, size, pm) mapped
static USHORT packet_dx, packet_fn;
static unsigned forwarded, tracks, calls, expected_size;
static int copy_mismatch;
#define getCL() packet_fn
#define getDX() packet_dx
#define setDX(x) (packet_dx=(x))
static ULONG packet_offset(void) { return packet_dx; }
#define GetDXRegister packet_offset
static void NoTranslation(void) { ++forwarded; }
static void IoctlReadWriteTrack(void) { ++tracks; }
static void DpmiSwitchToRealMode(void) {}
static void DpmiSwitchToProtectedMode(void) {}
#define DPMI_FLAT_TO_SEGMENTED(ptr, seg, off) do { \
    *(seg)=(USHORT)(((ptr)-IntelBase)>>4); *(off)=(USHORT)(((ptr)-IntelBase)&15); \
} while(0)
static void packet_dos(void)
{
    PUCHAR packet=IntelBase+((ULONG)getDS()<<4)+getDX();
    ++calls;
    if(packet!=SmallXlatBuffer || !SmallBufferInUse) { copy_mismatch=1; return; }
    /* Make a one-byte overrun in either copy direction observable. */
    if(memcmp(packet,mapped+7,expected_size) || packet[expected_size]!=0xa5) copy_mismatch=1;
    memset(packet,0x5a,SMALL_XLAT_BUFFER_SIZE);
}
#define DPMI_EXEC_INT(n) packet_dos()
#include "dpmi-ioctl.inc"

static int check_packets(PUCHAR high)
{
    mapped=high;
    for(packet_fn=0; packet_fn<256; ++packet_fn) {
        unsigned size=0, i;
        unsigned track=packet_fn==0x41 || packet_fn==0x61;
        switch(packet_fn) {
        case 0x40: size=40; break; /* no track layout entries */
        case 0x42: case 0x62: size=5; break;
        case 0x46: case 0x66: size=2+4+11+8; break;
        case 0x47: case 0x67: size=2; break;
        case 0x60: size=38; break;
        case 0x68: size=4; break;
        }
        forwarded=tracks=calls=0;
        setDS(0x23); packet_dx=7;
        memset(high,0,SMALL_XLAT_BUFFER_SIZE+8);
        expected_size=size;
        memset(SmallXlatBuffer,0xa5,SMALL_XLAT_BUFFER_SIZE);
        IOCTLBlockDevs();
        CHECK(!copy_mismatch && forwarded==(!size && !track) && tracks==track && calls==!!size);
        CHECK(getDS()==0x23 && packet_dx==7 && !SmallBufferInUse && !LargeBufferInUseCount);
        for(i=0;i<SMALL_XLAT_BUFFER_SIZE+8;++i)
            CHECK(high[i]==(i>=7 && i<7+size ? 0x5a : 0));
    }
    return 0;
}

int main(void) {
    PUCHAR a,b,c,high;
    USHORT length;
    unsigned i,j;
    union { ULONG align; VSAVEDSTATE value; } saved[16];
    CHECK(sizeof(void*)==4);
    CHECK(!check_dispatch());
    CHECK(sizeof(SAVEDCONTEXT)<sizeof(VSAVEDSTATE));
    IntelBase=calloc(1,0x200000);
    CHECK(IntelBase!=NULL);
    SmallXlatBuffer=IntelBase+0x1000; LargeXlatBuffer=IntelBase+0x2000;
    high=IntelBase+0x110000;
    CHECK(!check_packets(high));
    for(i=0;i<8192;i++) high[i]=(UCHAR)(i*17);
    a=DpmiMapAndCopyBuffer(IntelBase+0x9000,128);
    CHECK(a==IntelBase+0x9000 && !SmallBufferInUse && !LargeBufferInUseCount);
    DpmiUnmapAndCopyBuffer(a,a,128);
    a=DpmiMapAndCopyBuffer(high,128);
    CHECK(a==SmallXlatBuffer && SmallBufferInUse && !memcmp(a,high,128));
    b=DpmiAllocateBuffer(128); CHECK(b==LargeXlatBuffer && LargeBufferInUseCount==128);
    c=DpmiAllocateBuffer(4096); CHECK(c==LargeXlatBuffer+128 && LargeBufferInUseCount==4224);
    DpmiFreeBuffer(c,4096); DpmiFreeBuffer(b,128);
    CHECK(LargeBufferInUseCount==0);
    a[7]=0x81; DpmiUnmapAndCopyBuffer(high,a,128);
    CHECK(high[7]==0x81 && !SmallBufferInUse);
    a=DpmiMapAndCopyBuffer(high,4096);
    CHECK(a==LargeXlatBuffer && !memcmp(a,high,4096));
    DpmiFreeBuffer(a,4096); CHECK(!LargeBufferInUseCount);
    a=DpmiAllocateBuffer(8192); CHECK(a==LargeXlatBuffer && LargeBufferInUseCount==8192);
    b=DpmiAllocateBuffer(128); CHECK(b==SmallXlatBuffer);
    c=DpmiAllocateBuffer(1); CHECK(c==(PUCHAR)0xf00df00d);
    DpmiFreeAllBuffers(); CHECK(!SmallBufferInUse && !LargeBufferInUseCount);
    CHECK(DpmiCalcFcbLength((PUCHAR)"x")==0x25);
    CHECK(DpmiCalcFcbLength((PUCHAR)"\xff")==0x2c);
    mapped=high; selectorLimit=255; memset(high,0,256); memcpy(high,"ABC",3);
    a=DpmiMapString(8,0,&length);
    CHECK(length==8 && !memcmp(a,high,length));
    DpmiFreeBuffer(a,length); CHECK(!SmallBufferInUse);
    a=DpmiMapAndCopyBuffer(IntelBase+MAX_V86_ADDRESS-128,128);
    CHECK(a==SmallXlatBuffer); DpmiFreeBuffer(a,128);
    for(i=0;i<16;i++) {
        for(j=0;j<5;j++) regs[j]=(USHORT)(i*8+j);
        esp=0x12340000+i;
        DpmiSaveSegmentsAndStack(&saved[i].value);
    }
    for(i=16;i--;) {
        memset(regs,0xff,sizeof regs); esp=0;
        CHECK(DpmiRestoreSegmentsAndStack()==&saved[i].value);
        CHECK(esp==0x12340000+i);
        for(j=0;j<5;j++) CHECK(regs[j]==i*8+j);
    }
    CHECK(StateStack==NULL);
    free(IntelBase);
    printf("PASS %u controlled original buffer/state checks; exhaustion sentinel retained\n", checks);
    return 0;
}
