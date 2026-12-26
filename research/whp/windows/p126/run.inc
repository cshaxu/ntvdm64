#include <WinHvPlatform.h>
#include <intrin.h>
static WHV_PARTITION_HANDLE hv;
static volatile LONG ready;
static int seq,wrap,pmseen;
static void note(const char*fmt,...){
 char buf[400];va_list ap;DWORD nw;
 va_start(ap,fmt);int n=_vsnprintf(buf,sizeof(buf)-3,fmt,ap);va_end(ap);
 if(n<0)return;buf[n++]='\n';
 HANDLE h=CreateFileA("O:\\tmp\\WHP4C6\\cpu.log",FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_ALWAYS,0,0);
 WriteFile(h,buf,n,&nw,0);CloseHandle(h);
}
#define H(x) do{HRESULT hr=(x);if(FAILED(hr)){note("failure %d %x",__LINE__,hr);ExitProcess(88);}}while(0)

static volatile int stage,lastport;
extern LARGE_INTEGER qevNextDueTime;
extern void host_TimeStamp(PLARGE_INTEGER);
static HANDLE whp_due, slice_due, pause_due;
static volatile LONG clock_only;
static void watch_clock_only(BOOL enabled){
 if(InterlockedExchange(&clock_only,enabled)==enabled)return;
 if(enabled){
   LARGE_INTEGER next;next.QuadPart=-1000;
   SetWaitableTimer(slice_due,&next,0,NULL,NULL,FALSE);
 }else CancelWaitableTimer(slice_due);
}
static int sliced;
static void ev_update(unsigned on){
 if(!whp_due)return;
 if(!on){CancelWaitableTimer(whp_due);return;}
 LARGE_INTEGER now,dt;host_TimeStamp(&now);
 LONGLONG us=qevNextDueTime.QuadPart-now.QuadPart;
 dt.QuadPart=us>0?-10*us:-1;
 SetWaitableTimer(whp_due,&dt,0,NULL,NULL,FALSE);
}
static DWORD WINAPI watcher(void *unused){
 while(1){
  HANDLE waits[]={whp_due,slice_due};
  DWORD result=WaitForMultipleObjects(2,waits,FALSE,1800);
  if(result==WAIT_OBJECT_0+1){
   if(clock_only){
     if(ready&&stage==1)WHvCancelRunVirtualProcessor(hv,0,0);
     LARGE_INTEGER next;next.QuadPart=-1000;
     SetWaitableTimer(slice_due,&next,0,NULL,NULL,FALSE);
   }
   continue;
  }
  if(result==WAIT_OBJECT_0){
   if(ready)WHvCancelRunVirtualProcessor(hv,0,0);
   continue;
  }
  if(ready){
   note("watch %d stage %d port %x %x:%x mask %x",seq,stage,lastport,GET_CS_SELECTOR(),GET_EIP(),cpu_interrupt_map);
   if(stage==1)WHvCancelRunVirtualProcessor(hv,0,0);
  }
 }
}
static LONG CALLBACK errortrace(EXCEPTION_POINTERS *e){
 if(e->ExceptionRecord->ExceptionCode==0xc0000005)note("AV %p %p %x:%x",e->ExceptionRecord->ExceptionAddress,(void*)e->ExceptionRecord->ExceptionInformation[1],GET_CS_SELECTOR(),GET_EIP());
 return EXCEPTION_CONTINUE_SEARCH;
}
static void whp_start(void){AddVectoredExceptionHandler(1,errortrace);char mode[16]={0};GetEnvironmentVariableA("WHP_EXPERIMENT_CPU",mode,sizeof mode);use_whp=!strcmp(mode,"whp");if(use_whp){
 slice_due=CreateWaitableTimerExW(NULL,NULL,2,TIMER_ALL_ACCESS);
 pause_due=CreateWaitableTimerExW(NULL,NULL,2,TIMER_ALL_ACCESS);
 whp_due=CreateWaitableTimerExW(NULL,NULL,2,TIMER_ALL_ACCESS);
 if(!pause_due||!slice_due||!whp_due||!QueueUserWorkItem(watcher,NULL,WT_EXECUTELONGFUNCTION))ExitProcess(87);
 }note("engine %s",use_whp?"whp":"ccpu");}
static void whp_wake(void){mvdm_softpc_ccpu_wait_signal();if(ready)WHvCancelRunVirtualProcessor(hv,0,0);}
static void whp_end(void){if(hv){ready=0;WHvDeleteVirtualProcessor(hv,0);WHvDeletePartition(hv);hv=NULL;}}
static void whp_reset(void){if(hv)note("reset at %d",seq);whp_end();}
extern IU32 Length_of_M_area;
#include "mm.inc"
static void bootvp(void){
 UINT32 one=1; UINT64 mask=65;WHV_EXTENDED_VM_EXITS exits={0};exits.ExceptionExit=1;exits.X64CpuidExit=0;
 note("boot %p %x %x",CCPU_M,Length_of_M_area,SasWrapMask);
 H(WHvCreatePartition(&hv));
 H(WHvSetPartitionProperty(hv,WHvPartitionPropertyCodeProcessorCount,&one,sizeof one));
 H(WHvSetPartitionProperty(hv,WHvPartitionPropertyCodeExtendedVmExits,&exits,sizeof exits));
 H(WHvSetPartitionProperty(hv,WHvPartitionPropertyCodeExceptionExitBitmap,&mask,sizeof mask));
 H(WHvSetupPartition(hv));
 for(unsigned i=0;i<0x100000;i+=16384)if(i<0xa0000||i>=0xc0000)H(WHvMapGpaRange(hv,CCPU_M+i,i,16384,7));
 H(WHvMapGpaRange(hv,CCPU_M+0x100000,0x100000,Length_of_M_area-0x100000,7));
 H(WHvCreateVirtualProcessor(hv,0,0));initmm();ready=1;wrap=0;
}
extern BOOL host_hwint_hook(IS32);
static unsigned mmio,batched;
static int bulk_op(void){
 unsigned ip=GET_EIP(),a=GET_CS_BASE()+ip;
 if(ip>65520||a>=0x9fff0)return 0;
 unsigned char *b=CCPU_M+a;
 switch(*b){
 case 0x66:return b[1]==0xad && GET_SI()<=65532;
 case 0xaa:case 0xab:case 0xac:case 0xad:case 0xa4:case 0xa5:
  return GET_DI()<65535 && GET_SI()<65535;
 case 0x85:case 0x88:case 0x89:case 0x8a:case 0x8b:return b[1]>=192;
 case 0x74:case 0x75:case 0xe2:case 0x90:case 0xeb:return 1;
 default:return 0;
 }
}
extern LARGE_INTEGER qevNextDueTime;
extern void host_TimeStamp(PLARGE_INTEGER);

/* Lab-only guest timing observation, at the two PIC mask transitions.
 * Read VMM/VTD DDBs and this package's W9XTIMER diagnostics. */
static BOOL guest_read_dw(IU32 va, IU32 *out) {
 WHV_TRANSLATE_GVA_RESULT tr; UINT64 p;
 if((va&4095)>4092 || FAILED(WHvTranslateGva(hv,0,va,WHvTranslateGvaFlagValidateRead,&tr,&p))||tr.ResultCode||p+4>Length_of_M_area)return FALSE;
 memcpy(out,CCPU_M+p,4);return TRUE;
}
static IU32 inspect_ip,diag_data;
static void tmr_probe(const char *label) {
 static IU32 slot;
 IU32 address=GET_CS_BASE()+GET_EIP(),target=0,b=0;
 IU32 opt=0;
 if(guest_read_dw(address,&b))guest_read_dw(address+2,&opt);
 if((b&0xffff)==0x15ff)slot=opt;
 note("next ip=%08x opcode=%04x arg=%08x",address,b&65535,opt);
 if(slot)guest_read_dw(slot,&target);
 note("observe %s ip=%x slot=%08x target=%08x seq=%u",label,address,slot,target,seq);
 for(IU32 i=0;i+128<Length_of_M_area;i+=4) {
   const BYTE *p=CCPU_M+i;
   if(p[12]!='V'&&p[12]!='T')continue;
   if(!memcmp(p+12,"TMRCMP98",8)&&*(UINT32*)(p+80)==0x38524d54){
    diag_data=i;
    note("drv %s phase %u calls %u failures %u original=%08x",label,*(UINT32*)(p+84),*(UINT32*)(p+88),*(UINT32*)(p+92),*(UINT32*)(p+76));
   }
   IU16 dev=*(IU16*)(p+6);
   if((dev==1&&!memcmp(p+12,"VMM",3))||(dev==5&&!memcmp(p+12,"VTD",3))){
     IU32 start=*(IU32*)(p+48),len=*(IU32*)(p+52),value=0;
     if(start<0x80000000||!len||len>4096)continue;
     if(dev==5)guest_read_dw(start+28,&value);
     if(dev==1){
       IU32 dest=0,op1=0,op2=0,op3=0,op4=0;
       if(guest_read_dw(start+0x3f*4,&dest)){
         guest_read_dw(dest,&op1);guest_read_dw(dest+4,&op2);guest_read_dw(dest+8,&op3);guest_read_dw(dest+12,&op4);
         note("service1.3f slot=%08x target=%08x first=%08x %08x %08x %08x",start+0x3f*4,dest,op1,op2,op3,op4);
       }
     }
     note("ddb %s device=%u table=%08x count=%u index=%x vtd7=%08x",label,dev,start,len,slot>=start&&slot<start+len*4?(slot-start)/4:~0u,value);
   }
 }
}

static void whp_execute(ISM32 step){
 if(!ready)bootvp();
 /* biosDoInst supplies a flat, potentially >64K EDX with DS=0. For the
    ROM's V86 memory helpers form an equivalent legal segment:offset.
    The caller already saves and restores both registers. */
 if(GET_VM() && GET_CS_SELECTOR()==0xf000 && !GET_DS_SELECTOR() &&
    GET_EIP()>=0x3080 && GET_EIP()<=0x30d0 && !(GET_EIP()&15) &&
    GET_EDX()>0xffff && GET_EDX()<=0x10ffec){
    unsigned seg=GET_EDX()>0xffff0?0xffff:GET_EDX()>>4;
    static unsigned fix;
    if(++fix<=4)note("normalize %x lin=%x seg=%x",GET_EIP(),GET_EDX(),seg);
    SET_DS_SELECTOR(seg);SET_DS_BASE(seg<<4);SET_EDX(GET_EDX()-(seg<<4));
 }
 setjmp(*ccpu386ThrdExptnPtr());
 for(;;){
  stage=7;if(c_cpu_take_event(CPU_SIGALRM_EXCEPTION_MASK)){
    static unsigned tick;extern int timer_int_enabled;host_timer_event();
    extern ULONG EoiPending,EoiIntsPending,DelayIrqLine;extern int ticks_blocked;
    extern VDMVIRTUALICA VirtualIca[];
    if(!(++tick%32)){
      WHV_REGISTER_NAME q[]={WHvRegisterPendingInterruption,WHvRegisterInterruptState};
      WHV_REGISTER_VALUE o[2];H(WHvGetVirtualProcessorRegisters(hv,0,q,2,o));
      note("pending %x shadow %x",o[0].Reg32,o[1].Reg32);
    }
    if(!(tick%32))note("tick %d en %d mask %x eoi %u q %u delay %x irr %x isr %x imr %x count %d pending %d",tick,timer_int_enabled,cpu_interrupt_map,EoiPending,EoiIntsPending,DelayIrqLine,VirtualIca[0].ica_irr,VirtualIca[0].ica_isr,VirtualIca[0].ica_imr,VirtualIca[0].ica_count[0],VirtualIca[0].ica_cpu_int);
  }
  if(c_cpu_take_event(CPU_SIGIO_EXCEPTION_MASK))host_sigio_event();
  if(c_cpu_take_event(CPU_RESET_EXCEPTION_MASK)){c_cpu_reset();bootvp();}
  int blocked=0;
  if(cpu_interrupt_map&CPU_HW_INT_MASK){
   WHV_REGISTER_NAME regs[]={WHvRegisterPendingInterruption,WHvRegisterInterruptState,WHvRegisterPendingEvent};
   WHV_REGISTER_VALUE z[3]={0};
   H(WHvGetVirtualProcessorRegisters(hv,0,regs,3,z));
   if(z[2].ExceptionEvent.EventPending){static int hit;if(++hit<=16)note("pending fault %x at %x:%x",z[2].ExceptionEvent.Vector,GET_CS_SELECTOR(),GET_EIP());}
   blocked=z[2].ExceptionEvent.EventPending||z[0].PendingInterruption.InterruptionPending||z[1].InterruptState.InterruptShadow;
  }
  if(!blocked&&GET_IF()&&c_cpu_take_event(CPU_HW_INT_MASK)){
   IU32 hook;IU16 vec=ica_intack(&hook);
   {static int count[256];if(vec<256&&(++count[vec]<=6||!(count[vec]%32)))note("irq vec=%x n=%d",vec,count[vec]);}
   int taken=vec!=65535&&host_hwint_hook(vec);
   if(GET_PE()&&vec!=65535&&vec!=0x50){static int q;if(q++<180)note("ack %x taken %d %x:%x f%x sp%x",vec,taken,GET_CS_SELECTOR(),GET_EIP(),c_getEFLAGS(),GET_ESP());}
   if(vec!=65535&&!taken){if(!GET_PE()){EXT=EXTERNAL;do_intrupt(vec,FALSE,FALSE,0);}else{WHV_REGISTER_NAME n=WHvRegisterPendingInterruption;WHV_REGISTER_VALUE p={0};
    p.PendingInterruption.InterruptionPending=1;p.PendingInterruption.InterruptionVector=vec;
    H(WHvSetVirtualProcessorRegisters(hv,0,&n,1,&p));}}
  }
  if(cpu_heartbeat){
   LARGE_INTEGER tm;host_TimeStamp(&tm);
   if(qevNextDueTime.QuadPart&&tm.QuadPart>=qevNextDueTime.QuadPart)dispatch_q_event();
  }
  if(wrap!=(SasWrapMask==0xfffff)){
   wrap=!wrap;
   H(WHvUnmapGpaRange(hv,0x100000,65536));
   for(int i=0;i<65536;i+=16384)H(WHvMapGpaRange(hv,CCPU_M+(wrap?0:0x100000)+i,0x100000+i,16384,7));
  }

  static WHV_X64_SEGMENT_REGISTER last[6];
  WHV_REGISTER_NAME ids[]={WHvX64RegisterRax,WHvX64RegisterRcx,WHvX64RegisterRdx,WHvX64RegisterRbx,WHvX64RegisterRsp,WHvX64RegisterRbp,WHvX64RegisterRsi,WHvX64RegisterRdi,WHvX64RegisterRip,WHvX64RegisterRflags,WHvX64RegisterEs,WHvX64RegisterCs,WHvX64RegisterSs,WHvX64RegisterDs,WHvX64RegisterFs,WHvX64RegisterGs,WHvX64RegisterIdtr,WHvX64RegisterGdtr,WHvX64RegisterCr0,WHvX64RegisterLdtr,WHvX64RegisterTr,WHvX64RegisterCr3,WHvX64RegisterCr2};
  WHV_REGISTER_VALUE v[23]={0};
  for(int i=0;i<8;i++)v[i].Reg64=CCPU_GR[i];
  v[8].Reg64=GET_EIP();v[9].Reg64=c_getEFLAGS()|2;
  for(int i=0;i<6;i++){
   WHV_X64_SEGMENT_REGISTER *sg=&v[i+10].Segment;
   sg->Selector=GET_SR_SELECTOR(i);sg->Base=GET_SR_BASE(i);sg->Limit=(!GET_PE()&&i==CS_REG)?65535:GET_SR_LIMIT(i);
   if(GET_PE() && seq && last[i].Selector==sg->Selector && last[i].Base==sg->Base && last[i].Limit==sg->Limit && last[i].Default==GET_SR_AR_X(i)){sg->Attributes=last[i].Attributes;continue;}
   sg->Attributes=(i==CS_REG?0x9b:0x93)|(GET_SR_AR_X(i)?0x4000:0);
   if(GET_PE()){
     sg->Attributes=(sg->Limit>0xfffff?0x8000:0)|(GET_SR_AR_X(i)?0x4000:0)|(GET_SR_AR_DPL(i)<<5)|0x91|
       (i==CS_REG?8|(GET_SR_AR_R(i)<<1)|(GET_SR_AR_C(i)<<2):(GET_SR_AR_W(i)<<1)|(GET_SR_AR_E(i)<<2));
     if(!sg->Selector&&!GET_VM()&&!GET_SR_AR_R(i)&&i!=CS_REG)sg->Attributes=0;
   }
  }
  v[16].Table.Base=GET_PE()?GET_IDT_BASE():0;v[16].Table.Limit=GET_PE()?GET_IDT_LIMIT():1023;
  v[17].Table.Base=GET_GDT_BASE();v[17].Table.Limit=GET_GDT_LIMIT();
  v[18].Reg64=CCPU_CR[0]|16;
  v[19].Segment.Selector=GET_LDT_SELECTOR();v[19].Segment.Base=GET_LDT_BASE();v[19].Segment.Limit=GET_LDT_LIMIT();v[19].Segment.Attributes=0x82;
  v[20].Segment.Selector=GET_TR_SELECTOR();v[20].Segment.Base=GET_TR_BASE();v[20].Segment.Limit=GET_TR_LIMIT();v[20].Segment.Attributes=0x80|GET_TR_AR_SUPER()|2;
  v[21].Reg64=CCPU_CR[3];v[22].Reg64=CCPU_CR[2];

  if(!ready)bootvp();
  H(WHvSetVirtualProcessorRegisters(hv,0,ids,23,v));
  WHV_RUN_VP_EXIT_CONTEXT e={0};
  if((cpu_interrupt_map&CPU_HW_INT_MASK)&&(blocked||!GET_IF())){
   WHV_REGISTER_NAME name=WHvX64RegisterDeliverabilityNotifications;WHV_REGISTER_VALUE val={0};val.DeliverabilityNotifications.InterruptNotification=1;
   H(WHvSetVirtualProcessorRegisters(hv,0,&name,1,&val));
  }
  static int pgcount;
  if((CCPU_CR[0]&0x80000000u)&&++pgcount<15)note("pg %x:%x cr3 %x flags %x ss %x sp %x idt %x/%x",GET_CS_SELECTOR(),GET_EIP(),CCPU_CR[3],c_getEFLAGS(),GET_SS_SELECTOR(),GET_ESP(),GET_IDT_BASE(),GET_IDT_LIMIT());
  static DWORD stamp;
  DWORD now=GetTickCount();
  if(now-stamp>2000){
    if(lastport==0x16||lastport==0x5a){
      WHV_TRANSLATE_GVA_RESULT tt;UINT64 base=0xb8000;
      if(GET_PE()&&(CCPU_CR[0]&0x80000000)){
        H(WHvTranslateGva(hv,0,0xb8000,WHvTranslateGvaFlagValidateRead,&tt,&base));
        if(tt.ResultCode||base+4000>Length_of_M_area)base=0xb8000; note("mapped %x video %x", (int)base,CCPU_M[0x449]);
      }
      for(int y=0;y<25;y++){
       char row[81];for(int x=0;x<80;x++){unsigned char ch=base==0xb8000?phy_r8(0xb8000+160*y+2*x):CCPU_M[base+160*y+2*x];row[x]=ch>=32?ch:32;}
       int end=80;while(end&&row[end-1]==32)--end;row[end]=0;if(end)note("row %d %s",y,row);
      }
    }
    WHV_TRANSLATE_GVA_RESULT tr;WHV_GUEST_PHYSICAL_ADDRESS a;
    if(SUCCEEDED(WHvTranslateGva(hv,0,GET_CS_BASE()+GET_EIP(),WHvTranslateGvaFlagValidateExecute,&tr,&a))&&!tr.ResultCode&&a>=16&&a+16<Length_of_M_area){
      unsigned *z=(unsigned*)(CCPU_M+a);
      if(GET_PE()&&!GET_VM()&&lastport>=0x40&&lastport<=0x43&&a>=192&&a+64<Length_of_M_area){
       static unsigned sampled;
       if(sampled!=((unsigned)a>>6)){
        sampled=(unsigned)a>>6;
        for(int j=-12;j<4;j++)note("pit %08x %08x%08x%08x%08x",GET_EIP()+j*16,z[4*j],z[4*j+1],z[4*j+2],z[4*j+3]);
       }
      }
      note("code %x %08x %08x %08x %08x | %08x %08x %08x %08x ax %x cx %x dx %x bx %x si %x di %x fl %x", (int)a,z[-4],z[-3],z[-2],z[-1],z[0],z[1],z[2],z[3],GET_EAX(),GET_ECX(),GET_EDX(),GET_EBX(),GET_ESI(),GET_EDI(),c_getEFLAGS());
    }stamp=now;note("plane %u bytes %u",plane_groups,plane_bytes);note("mmio %u batches %u retired %u heartbeat %u",mmio,batched,retired,cpu_heartbeat);note("vp %d %x:%x cr0=%x int=%x if=%x",seq,GET_CS_SELECTOR(),GET_EIP(),CCPU_CR[0],cpu_interrupt_map,GET_IF());}
  if(0)note("before %d %x:%x flags %x",pgcount,GET_CS_SELECTOR(),GET_EIP(),c_getEFLAGS());
  for(unsigned repeat=0;;repeat++){
   stage=1;H(WHvRunVirtualProcessor(hv,0,&e,sizeof e));stage=2;
   if(e.ExitReason!=WHvRunVpExitReasonX64IoPortAccess||repeat==96||cpu_interrupt_map||cpu_heartbeat||
     e.VpContext.ExecutionState.InterruptShadow||e.VpContext.ExecutionState.InterruptionPending||e.VpContext.Rflags&0x10100||!e.VpContext.InstructionLength||!e.VpContext.Cs.Default||e.VpContext.Cs.Selector&3)break;
   WHV_X64_IO_PORT_ACCESS_CONTEXT *a=&e.IoPortAccess;
   if(a->AccessInfo.StringOp||a->AccessInfo.AccessSize!=1||a->PortNumber<0x40||a->PortNumber>0x43)break;
   WHV_REGISTER_NAME n[]={WHvX64RegisterRip,WHvX64RegisterRax};
   WHV_REGISTER_VALUE out[2]={0};out[0].Reg64=e.VpContext.Rip+e.VpContext.InstructionLength;
   IU32 x=(IU32)a->Rax;lastport=a->PortNumber;
   if(a->AccessInfo.IsWrite){OUT8(lastport,x);}else{IN8(&x,lastport);out[1].Reg64=(a->Rax&~255ull)|(x&255);}
   H(WHvSetVirtualProcessorRegisters(hv,0,n,a->AccessInfo.IsWrite?1:2,out));++seq;
  }
  if(0)note("after %d %x %x:%x",pgcount,e.ExitReason,e.VpContext.Cs.Selector,(int)e.VpContext.Rip);
  if(e.VpContext.ExecutionState.InterruptShadow&&(e.ExitReason==WHvRunVpExitReasonX64IoPortAccess||e.ExitReason==WHvRunVpExitReasonMemoryAccess)){
   WHV_REGISTER_NAME name=WHvRegisterInterruptState;
   WHV_REGISTER_VALUE z={0};H(WHvGetVirtualProcessorRegisters(hv,0,&name,1,&z));
   z.InterruptState.InterruptShadow=0;H(WHvSetVirtualProcessorRegisters(hv,0,&name,1,&z));
  }
  int handled=0;
  if(e.ExitReason==WHvRunVpExitReasonMemoryAccess){
   ++mmio;
   if((v[18].Reg64&1)&&e.MemoryAccess.Gpa>=0xa0000&&e.MemoryAccess.Gpa<0xc0000&&!(mmio%20000))
    note("miss %u %u %u %u %u %u CS %x:%x op %x len %d flags %x acc %d valid %d va %x map %x",miss[0],miss[1],miss[2],miss[3],miss[4],miss[5],e.VpContext.Cs.Selector,(int)e.VpContext.Rip,e.MemoryAccess.InstructionBytes[0],e.MemoryAccess.InstructionByteCount,(int)e.VpContext.Rflags,e.MemoryAccess.AccessInfo.AccessType,e.MemoryAccess.AccessInfo.GvaValid,(int)e.MemoryAccess.Gva,cpu_interrupt_map);

   if(e.MemoryAccess.AccessInfo.AccessType==WHvMemoryAccessWrite&&e.MemoryAccess.Gpa>=0xa0000&&
      e.MemoryAccess.Gpa<0xc0000&&(v[18].Reg64&1)&&!cpu_interrupt_map&&
      (!e.MemoryAccess.InstructionByteCount||e.MemoryAccess.InstructionBytes[0]==0xaa)){
     H(WHvGetVirtualProcessorRegisters(hv,0,ids,23,v));
     if(!(mmio%20000))note("sit %x/%x %x/%x %x/%x %x count %x flags %x",v[13].Segment.Attributes,v[10].Segment.Attributes,(int)v[13].Segment.Base,(int)v[10].Segment.Base,(int)v[6].Reg64,(int)v[7].Reg64,(int)v[8].Reg64,(int)v[1].Reg64,(int)v[9].Reg64);
     if(fast_plane(&e,v)){handled=1;goto sync_after_exit;}
   }
   if(!(e.VpContext.Rflags&0x10100)&&!(v[18].Reg64&1)&&e.MemoryAccess.Gpa>=0xa0000&&e.MemoryAccess.Gpa<0xc0000&&!cpu_interrupt_map){
    H(WHvGetVirtualProcessorRegisters(hv,0,ids,23,v));
    if(!(v[18].Reg64&1)&&!v[11].Segment.Default&&v[11].Segment.Base+v[8].Reg64<0xa0000){
     BYTE op=CCPU_M[v[11].Segment.Base+v[8].Reg64];
     if(op==0xf3&&(CCPU_M[v[11].Segment.Base+v[8].Reg64+1]==0xaf||CCPU_M[v[11].Segment.Base+v[8].Reg64+1]==0xae)){handled=3;goto sync_after_exit;}
     if(op==0xaa||op==0xab||op==0xa4||op==0xa5){handled=2;goto sync_after_exit;}
    }
   }
   WHV_EMULATOR_STATUS st={0};
   HRESULT hr=e.ExitReason==WHvRunVpExitReasonMemoryAccess?WHvEmulatorTryMmioEmulation(em,NULL,&e.VpContext,&e.MemoryAccess,&st):WHvEmulatorTryIoEmulation(em,NULL,&e.VpContext,&e.IoPortAccess,&st);
   if(FAILED(hr)||!st.EmulationSuccessful){note("emu %x %x %x:%x gpa %x",hr,st.AsUINT32,e.VpContext.Cs.Selector,(int)e.VpContext.Rip,(int)e.MemoryAccess.Gpa);ExitProcess(90);}
   handled=1;
  }
  H(WHvGetVirtualProcessorRegisters(hv,0,ids,23,v));
sync_after_exit:;
  static unsigned oldmode;static int modes;
  unsigned mode=(v[18].Reg64&0x80000001)|(v[9].Reg64&0x20000);
  if(mode!=oldmode){
   if(++modes<=40)note("mode %x seq %d exit %x from %x:%x to %x:%x fl %x idt %x/%x",mode,seq,e.ExitReason,GET_CS_SELECTOR(),GET_EIP(),v[11].Segment.Selector,(int)v[8].Reg64,(int)v[9].Reg64,(int)v[16].Table.Base,v[16].Table.Limit);
   oldmode=mode;
  }
  for(int i=0;i<8;i++)CCPU_GR[i]=(IU32)v[i].Reg64;
  SET_EIP((IU32)v[8].Reg64);SET_CPL(0);c_setEFLAGS((IU32)v[9].Reg64);SET_IF((v[9].Reg64>>9)&1);SET_VM((v[9].Reg64>>17)&1);
  for(int i=0;i<6;i++){
   WHV_X64_SEGMENT_REGISTER *sg=&v[i+10].Segment;

   last[i]=*sg;
   SET_SR_SELECTOR(i,sg->Selector);SET_SR_BASE(i,(IU32)sg->Base);SET_SR_LIMIT(i,sg->Limit);SET_SR_AR_X(i,sg->Default);
   SET_SR_AR_DPL(i,sg->DescriptorPrivilegeLevel);
   SET_SR_AR_R(i,sg->Present&&(!(sg->SegmentType&8)||(sg->SegmentType&2)));
   SET_SR_AR_W(i,(sg->SegmentType&10)==2);
   SET_SR_AR_C(i,(sg->SegmentType&12)==12);
   SET_SR_AR_E(i,(sg->SegmentType&12)==4);
  }
  if(v[18].Reg64&1){SET_IDT_BASE(v[16].Table.Base);SET_IDT_LIMIT(v[16].Table.Limit);}
  SET_GDT_BASE(v[17].Table.Base);SET_GDT_LIMIT(v[17].Table.Limit);
  CCPU_CR[0]=(IU32)v[18].Reg64;
  SET_CPL(GET_PE()?v[12].Segment.DescriptorPrivilegeLevel:0);
  SET_LDT_SELECTOR(v[19].Segment.Selector);SET_LDT_BASE(v[19].Segment.Base);SET_LDT_LIMIT(v[19].Segment.Limit);
  SET_TR_SELECTOR(v[20].Segment.Selector);SET_TR_BASE(v[20].Segment.Base);SET_TR_LIMIT(v[20].Segment.Limit);SET_TR_AR_SUPER(v[20].Segment.SegmentType);
  CCPU_CR[3]=v[21].Reg64;CCPU_CR[2]=v[22].Reg64;
  if(++seq==1||seq%100000==0)note("%d exit %x %04x:%x ax=%x",seq,e.ExitReason,GET_CS_SELECTOR(),GET_EIP(),GET_EAX());
  if(GET_PE()&&!pmseen){pmseen=1;note("protected mode %x:%x",GET_CS_SELECTOR(),GET_EIP());}
  stage=3;
  if(handled==3 && (GET_DI()==65535 || !GET_CX() || GET_ES_BASE()+GET_DI()<0xa0000 || GET_ES_BASE()+GET_DI()>0xbfffe || GET_DI()+1>GET_ES_LIMIT() || cpu_interrupt_map))handled=4;
  if(handled==3){
    BYTE *ip=CCPU_M+GET_CS_BASE()+GET_EIP();
    unsigned sz=ip[1]==0xaf?2:1;
    for(int j=0;j<96 && GET_CX() && !cpu_interrupt_map;j++){
     unsigned di=GET_DI(),a=GET_ES_BASE()+di;
     if(di+sz>65536 || a<0xa0000 || a+sz>0xc0000 || a>GET_ES_BASE()+GET_ES_LIMIT()-(sz-1))break;
     IU32 val=phy_r8(a);if(sz==2)val|=phy_r8(a+1)<<8;
     IU32 x=sz==2?GET_AX():GET_AL(),r=x-val,sign=sz==2?32768:128;
     SET_CF(x<val);SET_OF(!!((x^val)&(x^r)&sign));SET_SF(!!(r&sign));SET_ZF(x==val);
     SET_PF(!(__popcnt(r&255)&1));SET_AF(!!((x^val^r)&16));
     SET_DI(di+(GET_DF()?-sz:sz));SET_CX(GET_CX()-1);++retired;
     if(!GET_CX()||!GET_ZF()){SET_EIP(GET_EIP()+2);break;}
    }
    continue;
  }
  if(handled==2&&bulk_op()&&!cpu_interrupt_map&&cpu_heartbeat!=1){
    unsigned start=retired;
    ccpu(97);
    setjmp(*ccpu386ThrdExptnPtr());
    if(retired!=start){++batched;continue;}
  }
  if(handled==2||handled==4){
    WHV_EMULATOR_STATUS st={0};H(WHvEmulatorTryMmioEmulation(em,NULL,&e.VpContext,&e.MemoryAccess,&st));
    if(!st.EmulationSuccessful)goto bad;
    H(WHvGetVirtualProcessorRegisters(hv,0,ids,23,v));handled=1;goto sync_after_exit;
  }
  if(handled)continue;
  switch(e.ExitReason){
  case WHvRunVpExitReasonCanceled:
    if(clock_only){
      /* The saved IF may predate an IRET inside this VP run. Inspect the
         live instruction only after the cancel. A long LOOP-to-self is
         a delay, not productive work. Charge elapsed time to that loop
         without skipping its instructions or editing the guest clock. */
      WHV_TRANSLATE_GVA_RESULT tr;UINT64 addr;
      UINT32 ip=GET_CS_BASE()+GET_EIP();
      if(GET_IF()&&GET_PE()&&!GET_VM()&&GET_ECX()>=0x4000&&(ip&4095)<4095&&
         SUCCEEDED(WHvTranslateGva(hv,0,ip,WHvTranslateGvaFlagValidateExecute,&tr,&addr))&&
         !tr.ResultCode&&addr+2<=Length_of_M_area&&CCPU_M[addr]==0xe2&&CCPU_M[addr+1]==0xfe){
        static UINT32 prev_ip,prev_count;
        UINT32 count=GET_SR_AR_X(CS_REG)?GET_ECX():GET_CX();
        if(count>=0x4000&&(prev_ip!=ip||prev_count<=count)){
          LARGE_INTEGER tm;tm.QuadPart=-110000;
          if(diag_data&&sliced<3)note("running calls=%u",*(IU32*)(CCPU_M+diag_data+88));
          if(++sliced<40)note("spin %x:%x count %x delay %d",GET_CS_SELECTOR(),GET_EIP(),count,(int)-tm.QuadPart);
          if(SetWaitableTimer(pause_due,&tm,0,NULL,NULL,FALSE))WaitForSingleObject(pause_due,50);
        }
        prev_ip=ip;prev_count=count;
      }
    }
    break;
  case WHvRunVpExitReasonX64InterruptWindow:break;
  case WHvRunVpExitReasonX64Halt:
   stage=4;if(!cpu_interrupt_map&&!cpu_heartbeat)mvdm_softpc_ccpu_wait_for_event();break;
  case WHvRunVpExitReasonX64IoPortAccess:{
   WHV_X64_IO_PORT_ACCESS_CONTEXT *a=&e.IoPortAccess;
   if(a->AccessInfo.StringOp){
    unsigned size=a->AccessInfo.AccessSize,w=a->AccessInfo.IsWrite;
    int wide=e.VpContext.Cs.Default,seg=DS_REG;
    for(int j=0;j<e.VpContext.InstructionLength-1;j++){
     switch(a->InstructionBytes[j]){
     case 0x67:wide=!wide;break;
     case 0x2e:seg=CS_REG;break;case 0x26:seg=ES_REG;break;case 0x36:seg=SS_REG;break;
     case 0x64:seg=FS_REG;break;case 0x65:seg=GS_REG;break;
     case 0xf2:case 0xf3:case 0x66:case 0x3e:break;default:goto bad;
     }
    }
    unsigned mask=wide?~0u:65535;
    unsigned count=a->AccessInfo.RepPrefix?(GET_ECX()&mask):1;
    if(count){
     unsigned idx=w?GET_ESI():GET_EDI(),addr=GET_SR_BASE(w?seg:ES_REG)+(idx&mask);
     WHV_EMULATOR_IO_ACCESS_INFO io={w,a->PortNumber,size,0};
     for(unsigned i=0;i<size;i++){
      WHV_TRANSLATE_GVA_RESULT res;UINT64 pa;
      H(WHvTranslateGva(hv,0,addr+i,w?WHvTranslateGvaFlagValidateRead:WHvTranslateGvaFlagValidateWrite,&res,&pa));
      if(res.ResultCode!=WHvTranslateGvaResultSuccess||pa>=Length_of_M_area)goto bad;
      if(w)io.Data|=(unsigned)phy_r8((IU32)pa)<<(8*i);
      else{if(!i)ioemu(NULL,&io);phy_w8((IU32)pa,(IU8)(io.Data>>(8*i)));}
     }
     if(w)ioemu(NULL,&io);
     idx=(idx&~mask)|((idx+(GET_DF()?-size:size))&mask);
     if(w)SET_ESI(idx);else SET_EDI(idx);
     if(a->AccessInfo.RepPrefix){count--;SET_ECX((GET_ECX()&~mask)|count);}
    }
    if(!count||!a->AccessInfo.RepPrefix)SET_EIP(GET_EIP()+e.VpContext.InstructionLength);
    break;
   }

   IU32 x=GET_EAX(),port=a->PortNumber,n=a->AccessInfo.AccessSize;
   if(0&&GET_PE()&&(port==32||port==33||port==160||port==161)&&a->AccessInfo.IsWrite){static int q;if(q++<300)note("pic %x %x %x:%x sp%x",port,x&255,GET_CS_SELECTOR(),GET_EIP(),GET_ESP());}
   extern ULONG DelayIrqLine;
   ULONG oldDelayed=DelayIrqLine;
   stage=5;lastport=port;SET_EIP(GET_EIP()+e.VpContext.InstructionLength);
   if(a->AccessInfo.IsWrite){if(n==1)OUT8(port,x);else if(n==2)OUT16(port,x);else OUT32(port,x);}
   else if(n==1){IN8(&x,port);SET_AL(x);}else if(n==2){IN16(&x,port);SET_AX(x);}else{IN32(&x,port);SET_EAX(x);}
   if(a->AccessInfo.IsWrite&&port==0x21&&n==1){
     /* Only the timer is unmasked during guest timing calibration.
        Use live PIC state, never the guest build, CS, or EIP. */
     extern VDMVIRTUALICA VirtualIca[];
     BOOL enabled=GET_PE()&&!GET_VM()&&VirtualIca[0].ica_imr==0xfe;
     if(enabled&&!clock_only){static int logs;if(++logs<12)note("timer-only %x:%x",GET_CS_SELECTOR(),GET_EIP());}
     BOOL was=clock_only;
     watch_clock_only(enabled);
     IU32 here=GET_CS_BASE()+GET_EIP();
     if(!inspect_ip&&enabled&&!was&&GET_PE()&&(CCPU_CR[0]&0x80000000u)){
        tmr_probe("enter");
        if(diag_data&&*(IU32*)(CCPU_M+diag_data+84)==4){
          inspect_ip=here;
          IU32 word=0,operand=0;
          for(int j=0;j<72;j++)if(guest_read_dw(here+j,&word)&&((word&65535)==0x20cd||(word&65535)==0x15ff)&&guest_read_dw(here+j+2,&operand))note("time call %08x op=%04x arg=%08x",here+j,word&65535,operand);
        }
     }else if(inspect_ip&&here>inspect_ip&&here-inspect_ip<128){
        note("done calls=%u at %08x",*(IU32*)(CCPU_M+diag_data+88),here);
        tmr_probe("leave");inspect_ip=0;
     }
   }
   /* A newly armed sub-millisecond device completion must run before
      the next unbounded VP slice. Use the existing device deadline. */
   /* IRQ0 is a periodic time source. Waiting on its EOI feeds the
      next tick back into the acknowledgement path and starves the VP. */
   if(a->AccessInfo.IsWrite&&(DelayIrqLine&~oldDelayed&~1u)&&port!=0x20&&port!=0xa0&&qevNextDueTime.QuadPart){
     LARGE_INTEGER now,deadline=qevNextDueTime;host_TimeStamp(&now);
     LONGLONG left=deadline.QuadPart-now.QuadPart;
     static int samples;
     if(++samples<12)note("armed %u port %x lines %x us %d",seq,port,DelayIrqLine&~oldDelayed,(int)left);
     if(left>0&&left<=1000){
       LARGE_INTEGER due;due.QuadPart=-left*10;
       if(SetWaitableTimer(pause_due,&due,0,NULL,NULL,FALSE))WaitForSingleObject(pause_due,50);
     }
   }
   if(0&&port>=0x220&&port<=0x22f){
     static int last,count;
     int data=(port<<12)|(a->AccessInfo.IsWrite?0x100:0)|(GET_AX()&255);
     if(data!=last && ++count<120)note("sb %u %x:%x %s %x %x",seq,GET_CS_SELECTOR(),GET_EIP(),a->AccessInfo.IsWrite?"wr":"rd",port,GET_AX()&255);
     last=data;
   }
   break;}
  case WHvRunVpExitReasonX64Cpuid:{
   static unsigned hits;
   if(++hits<12)note("CPUID %x at %x:%x",GET_EAX(),GET_CS_SELECTOR(),GET_EIP());
   if(GET_EAX()==0){
    SET_EAX(1);SET_EBX(0x756e6547);SET_EDX(0x49656e69);SET_ECX(0x6c65746e);
   }else if(GET_EAX()==1){
    SET_EAX(0x481);SET_EBX(0);SET_ECX(0);SET_EDX(1);
   }else{SET_EAX(0);SET_EBX(0);SET_ECX(0);SET_EDX(0);}
   SET_EIP(GET_EIP()+e.VpContext.InstructionLength);break;
  }
  case WHvRunVpExitReasonException:{
   if(!e.VpException.ExceptionType){
    WHV_TRANSLATE_GVA_RESULT tx;UINT64 at;
    H(WHvTranslateGva(hv,0,GET_CS_BASE()+GET_EIP(),WHvTranslateGvaFlagValidateRead,&tx,&at));
    if(!tx.ResultCode&&at>=128&&at+16<Length_of_M_area){
     unsigned *z=(unsigned*)(CCPU_M+at);
     for(int j=-8;j<1;j++)note("divcode %08x %08x%08x%08x%08x",GET_EIP()+j*16,z[4*j],z[4*j+1],z[4*j+2],z[4*j+3]);
    }
    tmr_probe("divide");
    note("divide at %x:%x ax %x dx %x cx %x",GET_CS_SELECTOR(),GET_EIP(),GET_EAX(),GET_EDX(),GET_ECX());
    WHV_REGISTER_NAME r=WHvRegisterPendingEvent;WHV_REGISTER_VALUE z={0};
    z.ExceptionEvent.EventPending=1;H(WHvSetVirtualProcessorRegisters(hv,0,&r,1,&z));break;
   }
   IU32 at=GET_CS_BASE()+GET_EIP(); if(wrap&&at>=0x100000&&at<0x110000)at-=0x100000;
   if(CCPU_CR[0]&0x80000000u){
    WHV_TRANSLATE_GVA_RESULT res;UINT64 pa;
    H(WHvTranslateGva(hv,0,at,WHvTranslateGvaFlagValidateRead,&res,&pa));
    if(res.ResultCode!=WHvTranslateGvaResultSuccess)goto bad;
    at=(IU32)pa;
   }
   if(at>=Length_of_M_area-5)goto bad;
   BYTE *op=CCPU_M+at;
   if(e.VpException.ExceptionType!=6||op[0]!=196||(op[1]&252)!=196){
    static int illegal;
    if(++illegal<8)note("fault cr0 %x cr3 %x eflags %x idt %x/%x pa %x ins %x %x %x",CCPU_CR[0],CCPU_CR[3],(int)v[9].Reg64,GET_IDT_BASE(),GET_IDT_LIMIT(),at,e.VpException.InstructionBytes[0],e.VpException.InstructionBytes[1],e.VpException.InstructionBytes[2]);
    if(illegal<8)note("guest ud %x:%x base %x bytes %02x %02x %02x %02x %02x",GET_CS_SELECTOR(),GET_EIP(),GET_CS_BASE(),op[0],op[1],op[2],op[3],op[4]);
    WHV_REGISTER_NAME reg=WHvRegisterPendingEvent;WHV_REGISTER_VALUE exc={0};
    exc.ExceptionEvent.EventPending=1;exc.ExceptionEvent.Vector=6;
    H(WHvSetVirtualProcessorRegisters(hv,0,&reg,1,&exc));break;
   }
   int n=op[1]&3; IU32 imm=0;
   for(int i=0;i<n;i++)imm=(imm|op[3+i])<<8;
   imm|=op[2];SET_EIP(GET_EIP()+3+n);


   if(GET_PE()&&pgcount && imm!=254){static int bcount;if(++bcount<40)note("bop %x %x:%x",imm,GET_CS_SELECTOR(),GET_EIP());}
   stage=6;lastport=imm;if(CCPU_CR[0]&0x80000000u){extern void flush_tlb(void);flush_tlb();}if(imm==254)c_cpu_unsimulate();
   else if((imm&255)==254)EDL_fast_bop(imm);
   else{
     unsigned nr=op[2],bx=GET_BX(),sub=* (op+3);
     static unsigned vh; int watch=(nr==0x58 && ++vh<30);
     watch=nr==0x58&&!sub;if(watch)note("vdd before %d:%x ax=%x bx=%x ds=%x si=%x",seq,sub,GET_AX(),bx,GET_DS_SELECTOR(),GET_SI());
     in_C=1;bop(nr);in_C=0;
     if(watch)note("vdd after %d ax=%x cf=%d",seq,GET_AX(),GET_CF());
   }
   break;}
  default:bad:
   for(int j=10;j<21;j++)if(j<=15||j>=19)note("seg %d %x %x %x %x",j,v[j].Segment.Selector,(int)v[j].Segment.Base,v[j].Segment.Limit,v[j].Segment.Attributes);
   {WHV_TRANSLATE_GVA_RESULT res;UINT64 pa=0;
   if(SUCCEEDED(WHvTranslateGva(hv,0,GET_CS_BASE()+GET_EIP(),WHvTranslateGvaFlagValidateRead,&res,&pa))&&pa<Length_of_M_area-16)
     note("fault %x %x idt %x/%x cr2 %x opcode %08x %08x",res.ResultCode,(int)pa,GET_IDT_BASE(),GET_IDT_LIMIT(),CCPU_CR[2],*(DWORD*)(CCPU_M+pa),*(DWORD*)(CCPU_M+pa+4));}
   note("stop %x at %x:%x cr0 %x",e.ExitReason,GET_CS_SELECTOR(),GET_EIP(),CCPU_CR[0]);ExitProcess(89);
  }
 }
}
