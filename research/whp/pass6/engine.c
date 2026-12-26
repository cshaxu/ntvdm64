#include <WinHvPlatform.h>
#include <vdm.h>
extern WHV_PARTITION_HANDLE whp_partition;
BYTE *whp_physical(ULONG);
static int irq=-1;
void whp_queue_vector(BYTE vector){irq=vector;}
#define CHECK(x) do {if(!(x))return STATUS_UNSUCCESSFUL;} while(0)
static NTSTATUS execute(BOOL pm){
    VDM_TIB *t=NtCurrentTeb()->Vdm;
    WHV_PARTITION_HANDLE part=whp_partition;
    CHECK(t && part);
    WOW64_CONTEXT *c=&t->VdmContext;
    WHV_REGISTER_NAME regs[]={WHvX64RegisterRip,WHvX64RegisterRax,WHvX64RegisterRbx,WHvX64RegisterRcx,WHvX64RegisterRdx,WHvX64RegisterRsi,WHvX64RegisterRdi,WHvX64RegisterRsp,WHvX64RegisterRbp,WHvX64RegisterRflags,WHvX64RegisterCs,WHvX64RegisterDs,WHvX64RegisterEs,WHvX64RegisterSs,WHvX64RegisterFs,WHvX64RegisterGs};
    DWORD *fields[]={&c->Eip,&c->Eax,&c->Ebx,&c->Ecx,&c->Edx,&c->Esi,&c->Edi,&c->Esp,&c->Ebp,&c->EFlags,&c->SegCs,&c->SegDs,&c->SegEs,&c->SegSs,&c->SegFs,&c->SegGs};
    WHV_REGISTER_VALUE values[16]={0};
    WHV_RUN_VP_EXIT_CONTEXT ctx={0};

    for(int i=0;i<10;i++)values[i].Reg64=*fields[i];
    values[9].Reg64 &= ~0x20000ull;
#ifdef WHP_WORKER_ARENA
    extern BYTE *Ldt;
    extern USHORT LdtMaxSel;
    extern void whp_read_descriptor_fields(ULONG,ULONG*,ULONG*,USHORT*);
    WHV_REGISTER_NAME mode[]={WHvX64RegisterCr0,WHvX64RegisterLdtr};
    WHV_REGISTER_VALUE mv[2]={0};
    CHECK(SUCCEEDED(WHvGetVirtualProcessorRegisters(part,0,mode,2,mv)));
    extern BYTE *gdt;
    extern ULONG VdmSize;
    extern VDM_INTERRUPTHANDLER DpmiInterruptHandlers[256];
    WHV_REGISTER_NAME idtr=WHvX64RegisterIdtr;
    WHV_REGISTER_VALUE id={0};
    id.Table.Base=pm?VdmSize+2048:0;
    id.Table.Limit=pm?2047:1023;
    if(pm)for(int j=0;j<256;j++){
        VDM_INTERRUPTHANDLER h=DpmiInterruptHandlers[j];
        UINT64 gate=(h.Flags&VDM_INT_32)?0xef:0xe7;
        if(h.Flags&VDM_INT_INT_GATE)gate--;
        ((UINT64*)(gdt+2048))[j]=(h.Eip&65535)|((UINT64)h.CsSelector<<16)|(gate<<40)|((UINT64)(h.Eip>>16)<<48);
    }
    CHECK(SUCCEEDED(WHvSetVirtualProcessorRegisters(part,0,&idtr,1,&id)));
    mv[0].Reg64=(mv[0].Reg64&~1ull)|pm;
    if(pm){
        CHECK(Ldt && LdtMaxSel);
        mv[1].Segment.Base=(ULONG_PTR)Ldt-(ULONG_PTR)whp_physical(0);
        mv[1].Segment.Limit=LdtMaxSel;
        mv[1].Segment.Selector=8;
        mv[1].Segment.Attributes=0x82;
        for(int i=10;i<16;i++){
            ULONG sel=(WORD)*fields[i],base,limit;
            USHORT ar;
            if(!sel)continue;
            if((sel&~3u)==0x40){
                values[i].Segment.Base=0x400;values[i].Segment.Limit=65535;
                values[i].Segment.Selector=(WORD)sel;values[i].Segment.Attributes=0xf3;
                continue;
            }
            CHECK((sel&4) && (sel&~7u)+7<=LdtMaxSel);
            whp_read_descriptor_fields((ULONG)mv[1].Segment.Base+(sel&~7u),&base,&limit,&ar);
            values[i].Segment.Base=base;
            values[i].Segment.Limit=limit;
            values[i].Segment.Selector=(WORD)sel;
            values[i].Segment.Attributes=(ar&0xf0ff)|1;
        }
    }
    CHECK(SUCCEEDED(WHvSetVirtualProcessorRegisters(part,0,mode,pm?2:1,mv)));
#endif
    if(!pm)for(int i=10;i<16;i++){
        values[i].Segment.Base=(UINT64)*fields[i]<<4;
        values[i].Segment.Selector=(WORD)*fields[i];
        values[i].Segment.Limit=65535;
        values[i].Segment.Attributes=i==10?0x9b:0x93;
    }
    CHECK(SUCCEEDED(WHvSetVirtualProcessorRegisters(part,0,regs,16,values)));
    if(irq>=0){
        WHV_REGISTER_NAME n=WHvX64RegisterDeliverabilityNotifications;
        WHV_REGISTER_VALUE v={0};
        v.DeliverabilityNotifications.InterruptNotification=1;
        CHECK(SUCCEEDED(WHvSetVirtualProcessorRegisters(part,0,&n,1,&v)));
    }
    CHECK(SUCCEEDED(WHvRunVirtualProcessor(part,0,&ctx,sizeof ctx)));
    if(ctx.ExitReason==WHvRunVpExitReasonX64InterruptWindow){
        CHECK(irq>=0 && (ctx.VpContext.Rflags&512));
        WHV_REGISTER_NAME n[]={WHvX64RegisterDeliverabilityNotifications,WHvRegisterPendingInterruption};
        WHV_REGISTER_VALUE v[2]={0};
        v[1].PendingInterruption.InterruptionPending=1;
        v[1].PendingInterruption.InterruptionVector=(WORD)irq;
        CHECK(SUCCEEDED(WHvSetVirtualProcessorRegisters(part,0,n,2,v)));
        irq=-1;
        CHECK(SUCCEEDED(WHvRunVirtualProcessor(part,0,&ctx,sizeof ctx)));
    }
    CHECK(SUCCEEDED(WHvGetVirtualProcessorRegisters(part,0,regs,16,values)));
    for(int i=0;i<16;i++)*fields[i]=i<10?(DWORD)values[i].Reg64:values[i].Segment.Selector;
    WHV_REGISTER_NAME cr=WHvX64RegisterCr0;
    WHV_REGISTER_VALUE v;
    CHECK(SUCCEEDED(WHvGetVirtualProcessorRegisters(part,0,&cr,1,&v)));
    t->IntelMSW=(c->EFlags&0x20000)?0:(USHORT)v.Reg64;
    VDMEVENTINFO *e=&t->EventInfo;
    e->Size=sizeof *e;
    if(ctx.ExitReason==WHvRunVpExitReasonX64IoPortAccess){
        const WHV_X64_IO_PORT_ACCESS_CONTEXT *io=&ctx.IoPortAccess;
        CHECK(!io->AccessInfo.StringOp && io->AccessInfo.AccessSize<=2 && ctx.VpContext.InstructionLength);
        e->Event=VdmIO;
        e->InstructionSize=ctx.VpContext.InstructionLength;
        e->IoInfo.PortNumber=io->PortNumber;
        e->IoInfo.Size=(USHORT)io->AccessInfo.AccessSize;
        e->IoInfo.Read=!io->AccessInfo.IsWrite;
        return 0;
    }
    CHECK(ctx.ExitReason==WHvRunVpExitReasonException && ctx.VpException.ExceptionType==6);
    UINT64 off=ctx.VpContext.Cs.Base+c->Eip;
    BYTE bytes[3];
    for(unsigned j=0;j<3;j++){
        WHV_TRANSLATE_GVA_RESULT r;
        WHV_GUEST_PHYSICAL_ADDRESS gpa;
        CHECK(SUCCEEDED(WHvTranslateGva(part,0,off+j,WHvTranslateGvaFlagValidateExecute,&r,&gpa)));
        CHECK(r.ResultCode==WHvTranslateGvaResultSuccess && gpa<=MAXDWORD);
        BYTE *b=whp_physical((ULONG)gpa);
        CHECK(b);
        bytes[j]=*b;
    }
    CHECK(bytes[0]==0xc4 && bytes[1]==0xc4);
    e->Event=VdmBop;
    e->InstructionSize=3;
    e->BopNumber=bytes[2];
    return 0;
}
NTSTATUS FastEnterPm(void){return execute(TRUE);}
NTSTATUS NtVdmControl(VDMSERVICECLASS op,void *arg){
    if(op==VdmStartExecution)return execute(FALSE);
    if(op==VdmFeatures){*(ULONG *)arg=0;return 0;}
    return STATUS_NOT_IMPLEMENTED;
}
