#include <WinHvPlatform.h>
#include <vdm.h>
#include <stdlib.h>
extern WHV_PARTITION_HANDLE whp_partition;
extern BYTE *whp_physical(ULONG);
static WHV_REGISTER_VALUE readreg(WHV_REGISTER_NAME n){
    WHV_REGISTER_VALUE v;
    if(FAILED(WHvGetVirtualProcessorRegisters(whp_partition,0,&n,1,&v)))abort();
    return v;
}
static void writereg(WHV_REGISTER_NAME n,WHV_REGISTER_VALUE v){
    if(FAILED(WHvSetVirtualProcessorRegisters(whp_partition,0,&n,1,&v)))abort();
}
ULONG whp_getCR0(void){return (ULONG)readreg(WHvX64RegisterCr0).Reg64;}
ULONG whp_getCR3(void){return (ULONG)readreg(WHvX64RegisterCr3).Reg64;}
void whp_setCR0(ULONG x){
    WHV_REGISTER_VALUE v={0};v.Reg64=x;
    writereg(WHvX64RegisterCr0,v);
    ((PVDM_TIB)NtCurrentTeb()->Vdm)->IntelMSW=(USHORT)x;
}
void whp_setCR3(ULONG x){WHV_REGISTER_VALUE v={0};v.Reg64=x;writereg(WHvX64RegisterCr3,v);}
int whp_getPG(void){return whp_getCR0()>>31;}
int whp_getVM(void){return (readreg(WHvX64RegisterRflags).Reg64>>17)&1;}
unsigned whp_getCPL(void){return whp_getVM()?3:(whp_getCR0()&1)?readreg(WHvX64RegisterCs).Segment.Selector&3:0;}
ULONG whp_getCS_BASE(void){return (ULONG)readreg(WHvX64RegisterCs).Segment.Base;}
ULONG whp_getGDT_BASE(void){return (ULONG)readreg(WHvX64RegisterGdtr).Table.Base;}
USHORT whp_getGDT_LIMIT(void){return readreg(WHvX64RegisterGdtr).Table.Limit;}
void whp_setGDT_BASE_LIMIT(ULONG a,USHORT len){
    WHV_REGISTER_VALUE v={0};v.Table.Base=a;v.Table.Limit=len;
    writereg(WHvX64RegisterGdtr,v);
}
BOOL selector_outside_GDT_LDT(USHORT sel,ULONG *entry){
    ULONG offset=sel&~7u;
    if(sel&4){
        WHV_X64_SEGMENT_REGISTER t=readreg(WHvX64RegisterLdtr).Segment;
        if(!(t.Attributes&128) || offset+7>t.Limit)return TRUE;
        *entry=(ULONG)t.Base+offset;
    }else{
        WHV_X64_TABLE_REGISTER t=readreg(WHvX64RegisterGdtr).Table;
        if(!offset || offset+7>t.Limit)return TRUE;
        *entry=(ULONG)t.Base+offset;
    }
    return FALSE;
}
typedef struct {ULONG base,limit;USHORT AR;} DESCR;
void read_descriptor(ULONG addr,DESCR *out){
    BYTE bytes[8];
    for(int i=0;i<8;i++){
        WHV_TRANSLATE_GVA_RESULT r;
        WHV_GUEST_PHYSICAL_ADDRESS gpa;
        if(FAILED(WHvTranslateGva(whp_partition,0,addr+i,WHvTranslateGvaFlagValidateRead,&r,&gpa)) ||
           r.ResultCode!=WHvTranslateGvaResultSuccess || gpa>MAXDWORD)abort();
        BYTE *p=whp_physical((ULONG)gpa);
        if(!p)abort();
        bytes[i]=*p;
    }
    out->base=bytes[2]|(bytes[3]<<8)|(bytes[4]<<16)|((ULONG)bytes[7]<<24);
    out->limit=bytes[0]|(bytes[1]<<8)|((bytes[6]&15)<<16);
    if(bytes[6]&128)out->limit=(out->limit<<12)|4095;
    out->AR=bytes[5]|(bytes[6]<<8);
}
void whp_read_descriptor_fields(ULONG a,ULONG *b,ULONG *l,USHORT *r){
    DESCR v;read_descriptor(a,&v);*b=v.base;*l=v.limit;*r=v.AR;
}
ULONG getNT(void){return (((PVDM_TIB)NtCurrentTeb()->Vdm)->VdmContext.EFlags>>14)&1;}
ULONG getIOPL(void){return (((PVDM_TIB)NtCurrentTeb()->Vdm)->VdmContext.EFlags>>12)&3;}
static const WHV_REGISTER_NAME debug_regs[]={
    WHvX64RegisterDr0,WHvX64RegisterDr1,WHvX64RegisterDr2,WHvX64RegisterDr3,
    WHvX64RegisterDr6,WHvX64RegisterDr7
};
static BOOL is_debug_event(WHV_REGISTER_VALUE event){
    return event.ExceptionEvent.EventPending &&
        event.ExceptionEvent.EventType==WHvX64PendingEventException &&
        event.ExceptionEvent.Vector==1;
}
void ccpu_capture_debug_context(ULONG *dr,BOOL *pending){
    WHV_REGISTER_VALUE v[6];
    if(FAILED(WHvGetVirtualProcessorRegisters(whp_partition,0,debug_regs,6,v)))abort();
    for(int i=0;i<6;i++)dr[i]=(ULONG)v[i].Reg64;
    *pending=is_debug_event(readreg(WHvRegisterPendingEvent));
}
void ccpu_apply_debug_context(const ULONG *dr){
    WHV_REGISTER_VALUE v[6]={0};
    for(int i=0;i<6;i++)v[i].Reg64=dr[i];
    if(FAILED(WHvSetVirtualProcessorRegisters(whp_partition,0,debug_regs,6,v)))abort();
}
void ccpu_restore_debug_context(const ULONG *dr,BOOL pending){
    WHV_REGISTER_VALUE event=readreg(WHvRegisterPendingEvent);
    ccpu_apply_debug_context(dr);
    if(is_debug_event(event)==!!pending)return;
    if(event.ExceptionEvent.EventPending && pending)abort();
    event=(WHV_REGISTER_VALUE){0};
    if(pending){
        event.ExceptionEvent.EventPending=1;
        event.ExceptionEvent.EventType=WHvX64PendingEventException;
        event.ExceptionEvent.Vector=1;
    }
    writereg(WHvRegisterPendingEvent,event);
}
#include "compat/include/guest_memory_access.h"
// The command gate is a 16:16 call in virtual-8086 mode.
void CALLF(ULONG *target){
    WOW64_CONTEXT *c=&((PVDM_TIB)NtCurrentTeb()->Vdm)->VdmContext;
    WORD ip=(WORD)c->Eip,cs=(WORD)c->SegCs;
    WORD sp=(WORD)c->Esp;
    ULONG base=(WORD)c->SegSs*16u;
    if(!mvdm_softpc_guest_memory_copy_to(base+(WORD)(sp-2),(BYTE*)&cs,2)||
       !mvdm_softpc_guest_memory_copy_to(base+(WORD)(sp-4),(BYTE*)&ip,2))abort();
    c->Esp=(c->Esp&0xffff0000u)|(WORD)(sp-4);
    c->Eip=(WORD)target[0];c->SegCs=(WORD)target[1];
}
BOOL sas_init_pm_selectors(USHORT data,USHORT code){
    ULONG da,ca;
    const ULONG flat[]={0xffff,0x008ff300},rom[]={0xffff,0x008f9f0f};
    if(!(data&4)||!(code&4)||selector_outside_GDT_LDT(data,&da)||
        selector_outside_GDT_LDT(code,&ca)||da==ca)return FALSE;
    return mvdm_softpc_guest_memory_copy_to(da,(const BYTE*)flat,8) &&
        mvdm_softpc_guest_memory_copy_to(ca,(const BYTE*)rom,8);
}
