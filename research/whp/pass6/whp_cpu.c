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
    if(!pm)for(int i=10;i<16;i++){
        values[i].Segment.Base=(UINT64)*fields[i]<<4;
        values[i].Segment.Selector=(WORD)*fields[i];
        values[i].Segment.Limit=65535;
        values[i].Segment.Attributes=i==10?0x9b:0x93;
    }
    CHECK(SUCCEEDED(WHvSetVirtualProcessorRegisters(part,0,regs,pm?10:16,values)));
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
