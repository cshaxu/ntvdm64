from pathlib import Path
p=Path('pass6')
b=(p/'engine.c').read_text()
i=b.index('    if(irq>=0)')
j=b.index('    CHECK(SUCCEEDED(WHvGetVirtualProcessorRegisters(part,0,regs',i)
b=b[:i]+'''    extern volatile LONG *whp_vdm_state;
    extern int ica_intack(ULONG *);
    extern void host_ica_lock(void),host_ica_unlock(void);
    WHV_REGISTER_NAME notify=WHvX64RegisterDeliverabilityNotifications;
    for(;;){
        WHV_REGISTER_VALUE state={0};
        state.DeliverabilityNotifications.InterruptNotification=(*whp_vdm_state & VDM_INT_HARDWARE)!=0;
        CHECK(SUCCEEDED(WHvSetVirtualProcessorRegisters(part,0,&notify,1,&state)));
        CHECK(SUCCEEDED(WHvRunVirtualProcessor(part,0,&ctx,sizeof ctx)));
        if(ctx.ExitReason==WHvRunVpExitReasonCanceled)continue;
        if(ctx.ExitReason!=WHvRunVpExitReasonX64InterruptWindow)break;
        ULONG hook=0;
        host_ica_lock();
        LONG prev=InterlockedAnd(whp_vdm_state,~VDM_INT_HARDWARE);
        int vector=(prev&VDM_INT_HARDWARE)?ica_intack(&hook):-1;
        host_ica_unlock();
        if(vector<0)continue;
        CHECK(!hook);
        WHV_REGISTER_NAME pending=WHvRegisterPendingInterruption;
        WHV_REGISTER_VALUE v={0};
        v.PendingInterruption.InterruptionPending=1;
        v.PendingInterruption.InterruptionVector=(WORD)vector;
        CHECK(SUCCEEDED(WHvSetVirtualProcessorRegisters(part,0,&pending,1,&v)));
    }
'''+b[j:]
b=b.replace('static int irq=-1;\nvoid whp_queue_vector(BYTE vector){irq=vector;}','void whp_wake(void){if(whp_partition)WHvCancelRunVirtualProcessor(whp_partition,0,0);}')
(p/'live.c').write_text(b)
(p/'live.rsp').write_text((p/'engine.rsp').read_text().replace('engine.c','live.c'))
p=Path('pass12')
b=(p/'int.c').read_text()
i=b.index('    if (CurrentMonitorTeb != NtCurrentTeb())')
j=b.index('EarlyExit:',i)
b=b[:i]+'''    if(Type==CPU_HW_INT && CurrentMonitorTeb!=NtCurrentTeb()){
        extern void whp_wake(void);
        whp_wake();
    }
'''+b[j:]
(p/'irq64.c').write_text(b)
(p/'irq64.rsp').write_text((p/'irq.rsp').read_text().splitlines()[0]+'\nirq64.c')
p=Path('linktest')
(p/'live.rsp').write_text((p/'final.rsp').read_text().replace(r'pass6\engine.obj',r'pass6\live.obj').replace(r'pass12\int.obj',r'pass12\irq64.obj'))

# mouse64
p=Path('pass16')
b=(p/'mouse_io.c').read_text()
i=b.index('        sas_loadw (int_addr(0x10)')
j=b.index('MOUSE_VIDEO_IO_SEGMENT);',i)+len('MOUSE_VIDEO_IO_SEGMENT);')
b=b[:i]+'        int10_chained = FALSE; /* NTIO.SYS already dispatches MOUSE_VID_BOP. */'+b[b.index("\n#else\n#error DIVERGENCE MVDM-HOST-DIV-541",j):]
(p/'mouse64.c').write_text(b)
(p/'mouse64.rsp').write_text((p/'mouse.rsp').read_text().replace('mouse_io.c','mouse64.c').replace('mouse_io.obj','mouse64.obj'))
for n in ['live']:
 q=Path('linktest',n+'.rsp')
 q.write_text(q.read_text().replace('mouse_io.obj','mouse64.obj'))

# flat
p=Path('xp64/softpc.new/base/video')
b=(p/'vid.c').read_text().replace('*((unsigned char *)( video_pc_low_regen + ch_addr)) = ch;','sas_store(video_pc_low_regen+ch_addr,ch);')
(p/'flat.c').write_text(b)
(p/'flat.rsp').write_text((p/'vid.rsp').read_text().replace('vid.c','flat.c'))
for n in ['live']:
 q=Path('linktest',n+'.rsp')
 q.write_text(q.read_text().replace(r'video\vid.obj',r'video\flat.obj'))

# bindinput
p=Path('pass15')
for src,target in [('nt_event','event64')]:
 b=(p/(src+'.c')).read_text()
 if 'WHP event' not in b:
  b=b.replace('void nt_start_event_thread(void)\n{','#include "compat/include/thread_start_compat.h"\nvoid nt_start_event_thread(void)\n{').replace('ThreadInfo.EventMgr.Handle = CreateThread(NULL,','ThreadInfo.EventMgr.Handle = compat_runtime_create_winapi_thread_named(NULL,').replace('&ThreadInfo.EventMgr.ID);','&ThreadInfo.EventMgr.ID,"WHP event");')
 (p/(target+'.c')).write_text(b)
(p/'event64.rsp').write_text((p/'events.rsp').read_text().replace('nt_event.c','event64.c').replace('events.obj','event64.obj'))

# timed
p=Path('pass8')
b=(p/'nt_eoi.c').read_text()
i=b.index('       // Set Kernel timer')
j=b.index('#else',i)
b=b[:i]+'''       if(Delay==0xffffffff){
          whp_due[IrqLineNum]=0;
          DelayIrqLine &= ~IrqLine;
       }else{
          DelayIrqLine |= IrqLine;
          whp_due[IrqLineNum]=GetTickCount64()+(Delay+999)/1000;
       }
'''+b[j:]
b=b.replace('BOOL host_DelayHwInterrupt(int','''static ULONGLONG whp_due[16];
void whp_tick_irqs(void){
    ULONGLONG now=GetTickCount64();
    ULONG ready=0;
    host_ica_lock();
    for(int i=0;i<16;i++)if(whp_due[i] && whp_due[i]<=now){
        whp_due[i]=0;
        ready|=1u<<i;
    }
    if(ready){
        DelayIrqLine &= ~ready;
        ica_RestartInterrupts(ready);
    }
    host_ica_unlock();
}
BOOL host_DelayHwInterrupt(int''')
(p/'timed.c').write_text(b)
(p/'timed.rsp').write_text((p/'group.rsp').read_text().splitlines()[0]+'\ntimed.c')
p=Path('pass16')
for n in ['hbt']:
 b=(p/(n+'.c')).read_text().replace('RtcTick(&time);','RtcTick(&time);{extern void whp_tick_irqs(void);whp_tick_irqs();}')
 (p/(n+'64.c')).write_text(b)
 (p/(n+'64.rsp')).write_text((p/(n+'.rsp')).read_text().replace(n+'.c',n+'64.c').replace(n+'.obj',n+'64.obj'))
for n,h in [('live','hbt')]:
 q=Path('linktest',n+'.rsp')
 q.write_text(q.read_text().replace('nt_eoi.obj','timed.obj').replace(h+'.obj',h+'64.obj').replace(r'pass15\events.obj',r'pass15\event64.obj'))

# monitor_vga
p=Path('outer')
src=Path('../../src/compat/console/vga.c').resolve()
b=src.read_text().replace('size.X,size.Y,4,','size.X,size.Y,2,').replace('storage+4*','storage+2*').replace('line[4*x','line[2*x')
(p/'monitor_vga.c').write_text(b)
(p/'monitor_vga.rsp').write_text((p/'291_vga.rsp').read_text().split(' /Fo')[0]+' /I"'+str(src.parent)+'" /Foouter/monitor_vga.obj /c outer/monitor_vga.c')
q=Path('linktest/live.rsp')
q.write_text(q.read_text().replace('linear.obj','nt_graph.obj').replace('291_vga.obj','monitor_vga.obj'))
