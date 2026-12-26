#include "compat/include/guest_location.h"
#include "compat/include/guest_memory_access.h"
#include "../rom_test_boundary.h"
PVOID NTVDMpLockPrefixTable;
MYFARPROC WOWEnterVxDMutex,WOWLeaveVxDMutex;
static WHV_PARTITION_HANDLE part;
static BYTE *ram;
static unsigned delta;
static unsigned starts,fast,stops,cli;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed %s line %d\n",#x,__LINE__);exit(2);}}while(0)

extern void memory_size(void);
extern void init_ivt(void);

extern WHV_PARTITION_HANDLE whp_partition;
BYTE *whp_physical(ULONG);
void sas_init(ULONG);
void sas_term(void);
void sas_connect_memory(ULONG,ULONG,int);
void sas_storew(ULONG,WORD);
WORD sas_w_at(ULONG);
void sas_enable_20_bit_wrapping(void);
void sas_disable_20_bit_wrapping(void);
static void reset_seen(void){
    CHECK(getCS()==0xf000 && getEIP()==0xe05e);
    init_ivt();called++;
}
static void boot_seen(void){
    CHECK(getCS()==0xf000 && getEIP()==0xe703 && called==1);
    stops++;host_unsimulate();
}
static void done(void){
    CHECK(*(WORD*)(ram+0x7bfa)==(stops==1?0x1002:0x1102));
    CHECK(getCS()==0 && (getEIP()==0x1005 || getEIP()==0x1105) && getAX()==640);
    stops++;host_unsimulate();
}
void whp_queue_vector(BYTE);
#define TRY(x) do { HRESULT hr=(x); if(FAILED(hr)){printf("%s: %08lx\n",#x,hr);return 1;} } while(0)
int main(void) {

    sas_term();
    sas_init(2<<20);
    WHV_PARTITION_HANDLE p=whp_partition;
    BYTE *mem=whp_physical(0);
    sas_storew(0x100500,0x1122);sas_storew(0x500,0x3344);
    sas_enable_20_bit_wrapping();
    CHECK(sas_w_at(0x100500)==0x3344);
    sas_disable_20_bit_wrapping();
    CHECK(sas_w_at(0x100500)==0x1122);
    WHV_REGISTER_NAME regs[]={WHvX64RegisterCs,WHvX64RegisterRip,WHvX64RegisterRflags,WHvX64RegisterCr0,WHvX64RegisterDs,WHvX64RegisterSs,WHvX64RegisterEs,WHvX64RegisterFs,WHvX64RegisterGs};
    WHV_REGISTER_VALUE v[9]={0};

    part=p;ram=mem;
    FILE *f=fopen("../../src/mvdm-guest/softpc.new/roms/bios4.rom","rb");
    CHECK(f && fread(mem+0xfe000,1,8191,f)==8191);fclose(f);


    sas_connect_memory(0xfe000,0xfffff,2);
    sas_storew(0xffff0,0);
    CHECK(sas_w_at(0xffff0)==0x5bea);
    sas_storew(0x413,640);
    BYTE check[]={0xcd,0x12,0xc4,0xc4,0xfe};
    memcpy(mem+0x1000,check,sizeof check);
    BIOS[0]=reset_seen; BIOS[0x19]=boot_seen; BIOS[0x12]=memory_size; BIOS[0xfe]=done;
    for(int step=0;step<3;step++){
        v[0].Segment.Base=step?0:0xf0000;
        v[0].Segment.Selector=step?0:0xf000;
        v[0].Segment.Limit=v[4].Segment.Limit=65535;
        v[0].Segment.Attributes=0x9b;v[4].Segment.Attributes=0x93;
        v[1].Reg64=step?0x1000:0xfff0;v[2].Reg64=2;v[3].Reg64=0x30;
        v[5]=v[6]=v[7]=v[8]=v[4];
        TRY(WHvSetVirtualProcessorRegisters(p,0,regs,9,v));
        WHV_REGISTER_NAME sp=WHvX64RegisterRsp;
        WHV_REGISTER_VALUE stack={0};stack.Reg64=0x7c00;
        TRY(WHvSetVirtualProcessorRegisters(p,0,&sp,1,&stack));
        tib.NumTasks=-1;setEIP((ULONG)v[1].Reg64);
        setCS(step?0:0xf000);setESP(0x7c00);setEFLAGS(2);setEAX(0);
        if(step==2){
            BYTE irq[]={0xfb,0x90,0xc4,0xc4,0xfe};
            memcpy(mem+0x1100,irq,sizeof irq);
            setEIP(0x1100);whp_queue_vector(0x12);
        }
        cpu_simulate();
        TRY(WHvGetVirtualProcessorRegisters(p,0,&sp,1,&stack));
        CHECK(stack.Reg64==(step?0x7c00:0x7bfa) && stops==step+1);
        printf("test=%d SP=%04llx PASS\n",step,stack.Reg64);
    }
    CHECK(getIF() && getAX()==640);

    mvdm_guest_location loc={0x200,4095,1};
    mvdm_guest_location_lease lease;
    BYTE sample[2]={0x11,0x22},result[2];
    CHECK(mvdm_guest_location_copy_to_guest(&loc,sample,2));
    CHECK(mvdm_guest_location_acquire(&loc,2,3,&lease));
    CHECK(!memcmp(lease.bytes,sample,2));
    lease.bytes[1]=0x77;
    CHECK(mvdm_guest_location_release(&lease,0) && mem[0x3000]==0x22);
    CHECK(mvdm_guest_location_acquire_vm(&loc,0,2,3,&lease));
    lease.bytes[1]=0x33;
    CHECK(mvdm_guest_location_release(&lease,1));
    CHECK(mvdm_softpc_guest_memory_copy_from(0x2fff,result,2) && result[0]==0x11 && result[1]==0x33);
    mem[0xfdfff]=0x44;
    CHECK(!mvdm_softpc_guest_memory_copy_to(0xfdfff,sample,2) && mem[0xfdfff]==0x44);
    CHECK(!mvdm_guest_location_acquire_vm(&loc,UINT32_MAX,2,1,&lease));
    puts("WHP page crossing, commit/discard, ROM boundary PASS");
    extern void ccpu_capture_debug_context(ULONG *,BOOL *);
    extern void ccpu_restore_debug_context(const ULONG *,BOOL);
    extern void ccpu_apply_debug_context(const ULONG *);
    ULONG saved[6],observed[6],changed[6];
    BOOL pending,original;
    ccpu_capture_debug_context(saved,&original);
    memcpy(changed,saved,sizeof saved);
    changed[0]=0x12345678;
    ccpu_apply_debug_context(changed);
    ccpu_capture_debug_context(observed,&pending);
    CHECK(!memcmp(changed,observed,sizeof changed) && pending==original);
    ccpu_restore_debug_context(saved,TRUE);
    ccpu_capture_debug_context(observed,&pending);
    CHECK(pending && !memcmp(saved,observed,sizeof saved));
    ccpu_restore_debug_context(saved,original);
    ccpu_capture_debug_context(observed,&pending);
    CHECK(pending==original && !memcmp(saved,observed,sizeof saved));
    puts("WHP DR0-3/6/7 and pending DB PASS");
    extern BOOL sas_manage_xms(void *,ULONG,int);
    extern BOOL sas_init_pm_selectors(USHORT,USHORT);
    extern void CALLF(ULONG *);
    mem[0x130000]=0x44;
    CHECK(sas_manage_xms((void*)0x130000,4096,2) && !whp_physical(0x130000));
    CHECK(!mvdm_softpc_guest_memory_copy_from(0x130000,result,1));
    CHECK(sas_manage_xms((void*)0x130000,4096,1) && mem[0x130000]==0);
    CHECK(!sas_manage_xms((void*)0x1fffff,2,1));
    WHV_REGISTER_NAME ld=WHvX64RegisterLdtr;
    WHV_REGISTER_VALUE ldt={0};
    ldt.Segment.Attributes=0x82;ldt.Segment.Base=0x6000;ldt.Segment.Limit=23;
    TRY(WHvSetVirtualProcessorRegisters(p,0,&ld,1,&ldt));
    CHECK(sas_init_pm_selectors(12,20));
    CHECK(*(UINT64*)(mem+0x6008)==0x008ff3000000ffffull);
    CHECK(*(UINT64*)(mem+0x6010)==0x008f9f0f0000ffffull);
    CHECK(!sas_init_pm_selectors(12,28));
    ULONG dest[2]={0x62,0xa0};
    tib.VdmContext.SegSs=0;tib.VdmContext.Esp=0x7800;
    tib.VdmContext.SegCs=0x310;tib.VdmContext.Eip=0x234;
    CALLF(dest);
    CHECK(tib.VdmContext.Esp==0x77fc && tib.VdmContext.Eip==0x62 && tib.VdmContext.SegCs==0xa0);
    CHECK(sas_w_at(0x77fc)==0x234 && sas_w_at(0x77fe)==0x310);
    puts("WHP XMS, LDT descriptors, far call stack PASS");
    sas_term();
    puts("WHP SAS ROM/IVT/IRQ PASS");
    return 0;
}
