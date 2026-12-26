from pathlib import Path
import subprocess,re
p=Path('../../src/ntvdm-exe/softpc/mvdm_standalone_worker.c').resolve()
b=p.read_text()
a=b.index('int main(')
b=r'''#include <windows.h>
#include <stdio.h>
void whp_boot_trace(const char *s,ULONG_PTR v){
    char dir[MAX_PATH];GetModuleFileNameA(NULL,dir,MAX_PATH);
    strcpy_s(strrchr(dir,'\\')+1,11,"boot.trace");
    FILE *f=fopen(dir,"a");
    if(f){fprintf(f,"%s %llx\n",s,v);fclose(f);}
}
#include <signal.h>
static void stoptrace(int sig){
    void *pc[15];USHORT count=CaptureStackBackTrace(0,15,pc,NULL);
    for(int i=0;i<count;i++)whp_boot_trace("return",(ULONG_PTR)pc[i]-(ULONG_PTR)GetModuleHandle(NULL));
}
static LONG WINAPI fault(PEXCEPTION_POINTERS e){
    whp_boot_trace("exception",e->ExceptionRecord->ExceptionCode); if(e->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION){
        whp_boot_trace("fault RVA",e->ContextRecord->Rip-(ULONG_PTR)GetModuleHandle(NULL));
        whp_boot_trace("address",e->ExceptionRecord->ExceptionInformation[1]);
        whp_boot_trace("ip",e->ContextRecord->Rip);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
'''+b
for k in ['    BOOL text=TRUE;', '    DWORD error=ntvdm_exe_mvdm_standalone_worker_begin(text);','    int status=mvdm_softpc_prepare(argc,argv);']:
 assert k in b
 b=b.replace(k,('    signal(SIGABRT,stoptrace); AddVectoredExceptionHandler(1,fault);\n' if 'BOOL text' in k else '')+'    whp_boot_trace("'+k.strip().split('=')[0]+'",0);\n'+k)
b=b.replace('    DWORD result=ntvdm_exe_worker_lifecycle_exit_result','    whp_boot_trace("begin rc",error);\n    DWORD result=ntvdm_exe_worker_lifecycle_exit_result').replace('    int cleanup=', '    whp_boot_trace("result",result);\n    int cleanup=')
Path('linktest/boot.c').write_text(b)
flags=Path('outer/505_mvdm_standalone_worker.rsp').read_text().split('/Fo')[0]
Path('linktest/boot.rsp').write_text(flags+' /I"'+str(p.parent)+'" /Folinktest/boot.obj /c linktest/boot.c')
subprocess.run(['cl','@linktest/boot.rsp'],check=True)
s=Path('linktest/link.rsp').read_text().replace('outer\\505_mvdm_standalone_worker.obj','linktest/boot.obj').replace('/out:linktest/ntvdm.exe','/map:linktest/boot.map /out:linktest/trace.exe')
for name,src,rsp,old,markers in [
 ('nt_msscs','pass16/nt_msscs.c','pass16/group.rsp','pass16/nt_msscs.obj',['IsFirst = GetNextVDMCommand(NULL);','AddSystemFiles();','CMDInit (argc,argv);','DpmiEnableIntHooks();','io_init();','reset();','scs_init(argc, argv);','dw = NtvdmGetSystemDirectoryA(buffer, sizeof(buffer));','setCS(NTIO_LOAD_SEGMENT);','setIP(NTIO_LOAD_OFFSET);']),
 ('nt_reset','pass16/nt_reset.c','pass16/group.rsp','pass16/nt_reset.obj',['InitializeIcaLock();','host_ica_lock();','init_host_uis();','nt_start_event_thread();','ConsoleInit();','ResumeThread(ThreadInfo.HeartBeat.Handle);','WaitIcaLockFullyInitialized();']),
 ('nt_hosts','../../src/mvdm-host/softpc.new/host/src/nt_hosts.c','pass15/group.rsp','pass17/nt_hosts.obj',['InitScreenDesc();']),
 ('ntvdm','../../src/mvdm-host/softpc.new/obj.vdm/ntvdm.c','pass7/softpc.new/obj.vdm/group.rsp','pass7/softpc.new/obj.vdm/ntvdm.obj',['TimerInit();','CpuEnvInit();','nls_init();','ret = host_main(argc, argv);']),
 ('main','pass12/main.c','pass12/irq.rsp','pass12/main.obj',['host_applInit(argc,argv);','gfi_init();','init_virtual_drivers();','config();','cmos_pickup();','cpu_init();','(VOID) setup_global_data_ptr();','setup_vga_globals();','host_init_screen();','InitialiseDosEmulation(argc, argv);','host_start_cpu();']),
 ('config','pass15/config.c','pass15/group.rsp','pass15/config.obj',['process_pif_exe(PifName);','sas_term ();','sas_init(vdmMemorySize*ONEKB);'])]:
 source=Path(src).read_text().expandtabs()
 if name=='nt_msscs':
  for call in ['DemInit','XMSInit','DBGInit']:
   source=source.replace('if(!'+call+' (argc,argv))', 'whp_boot_trace("'+call+'",0); if(!'+call+' (argc,argv))')
 if name=='nt_hosts':
  source='#define NTVDM\n#define MVDM_OPEN_CONSOLE 1\n'+source.replace('DisplayErrorTerm(EHS_FUNC_FAILED,GetLastError(),__FILE__,__LINE__);','{whp_boot_trace("console error",GetLastError()); whp_boot_trace("line",__LINE__); DisplayErrorTerm(EHS_FUNC_FAILED,GetLastError(),__FILE__,__LINE__);}')
 for marker in markers:
  source=re.sub(r'(?m)^ +'+re.escape(marker),' whp_boot_trace("'+marker+'",0); '+marker+' whp_boot_trace("done",0);',source,1)
 f=Path('linktest')/(name+'.c')
 f.write_text('extern void whp_boot_trace(const char *,unsigned __int64);\n'+source)
 Path('linktest/'+name+'.rsp').write_text(Path(rsp).read_text().splitlines()[0]+' /I'+str(Path(src).resolve().parent)+' /Folinktest/'+name+'.obj /c '+str(f))
 subprocess.run(['cl','@linktest/'+name+'.rsp'],check=True)
 assert old.replace('/','\\') in s
 s=s.replace(old.replace('/','\\'),'linktest/'+name+'.obj')
Path('linktest/debug.rsp').write_text(s)
subprocess.run(['link','@linktest/debug.rsp'],check=True)
