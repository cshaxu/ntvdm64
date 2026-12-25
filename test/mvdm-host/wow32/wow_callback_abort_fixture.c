/* Retain the existing four original-body assertions. Only its service doubles
 * are extended here; the complete original wcall16 and actual control facade
 * are independently compiled by the producer. Not real guest/CPU evidence. */
#define main fixture_original_four
#define host_simulate fixture_old_simulate
#define GetPModeVDMPointerAssert fixture_old_resolver
#include "wow_original_callback_frame_fixture.c"
#undef main
#undef host_simulate
#undef GetPModeVDMPointerAssert


#include "../../../src/compat/wow/wow_user_native_call_interface.h"
#include "../../../src/compat/wow/wow_user_session_binding_interface.h"


/* The complete B translation unit also owns native extensions. They are
 * outside this frame/abort fixture; reaching one is a test failure. */
BOOL WINAPI compat_wow_user_native_call_begin(compat_wow_user_native_call *call)
{ (void)call; ExitProcess(95); return FALSE; }
BOOL WINAPI compat_wow_user_native_call_end(compat_wow_user_native_call *call)
{ (void)call; ExitProcess(95); return FALSE; }
DWORD FASTCALL wow_original_WK32ICallProc32(PVDMFRAME frame)
{ (void)frame; ExitProcess(95); return 0; }
ULONG FASTCALL wow_original_WMM32CallProc32(PVDMFRAME frame)
{ (void)frame; ExitProcess(95); return 0; }
VOID WINAPI wow_original_WOWYield16(VOID) { ExitProcess(95); }
VOID WINAPI wow_original_WOWDirectedYield16(WORD task_id)
{ (void)task_id; ExitProcess(95); }

static unsigned mvdm_host_wow32_test_callback_scopes;
static compat_wow_user_runtime_thread mvdm_host_wow32_test_callback_binding;
compat_wow_user_runtime_thread *WINAPI wow_user_runtime_current(void) { return &mvdm_host_wow32_test_callback_binding; }
BOOL WINAPI compat_wow_user_enter_task(compat_wow_user_runtime_thread *t)
{
    if(t!=&mvdm_host_wow32_test_callback_binding)++mvdm_host_wow32_test_errors;
    t->exclusive_held=TRUE;
    ++mvdm_host_wow32_test_callback_scopes;
    return TRUE;
}
BOOL WINAPI wow_user_runtime_leave(compat_wow_user_runtime_thread *t)
{
    if(t!=&mvdm_host_wow32_test_callback_binding || mvdm_host_wow32_test_callback_scopes!=1)++mvdm_host_wow32_test_errors;
    --mvdm_host_wow32_test_callback_scopes;
    t->exclusive_held=FALSE;
    return TRUE;
}
static WORD mvdm_host_wow32_test_cs_value=0x2467;
static int32_t mvdm_host_wow32_test_pe_value=1,mvdm_host_wow32_test_vm_value,mvdm_host_wow32_test_cpl_value=3;
static BOOL mvdm_host_wow32_test_active=TRUE;
static unsigned mvdm_host_wow32_test_variant;
static DWORD mvdm_host_wow32_test_expected_callback,mvdm_host_wow32_test_shared_change;
USHORT __cdecl getCS(void) {return mvdm_host_wow32_test_cs_value;}
USHORT __cdecl getAX(void) {return 0;}
USHORT __cdecl getBX(void) {return 0;}
USHORT __cdecl getBP(void) {return 0;}
USHORT __cdecl getSI(void) {return 0;}
USHORT __cdecl getDI(void) {return 0;}
/* Immutable pre-repair source calls this removed, default-off observer.
 * It owns no callback state; the counterfactual tests leave tracing disabled. */
void WINAPI wow_callback_frame_trace(const char *phase, uint32_t ret_id,
    uint32_t stack, uint32_t callback_stack, uint32_t linear, uint16_t task_id,
    uint32_t procedure, uint16_t message, uint32_t parameter)
{
    (void)phase; (void)ret_id; (void)stack; (void)callback_stack; (void)linear;
    (void)task_id; (void)procedure; (void)message; (void)parameter;
}
int32_t __cdecl c_getPE(void) {return mvdm_host_wow32_test_pe_value;}
int32_t __cdecl c_getVM(void) {return mvdm_host_wow32_test_vm_value;}
int32_t __cdecl c_getCPL(void) {
    if (mvdm_host_wow32_test_variant == 5) {
        mvdm_host_wow32_test_cs_value = 0x3347;
        RaiseException(0xe4470002,0,0,NULL);
    }
    return mvdm_host_wow32_test_cpl_value;
}
void __cdecl c_setPE(int32_t value) {mvdm_host_wow32_test_pe_value=value;}
void __cdecl c_setVM(int32_t value) {mvdm_host_wow32_test_vm_value=value;}
void __cdecl c_setCPL(int32_t value) {mvdm_host_wow32_test_cpl_value=value;}
int32_t __cdecl c_setCS(uint16_t value) {mvdm_host_wow32_test_cs_value=value;return mvdm_host_wow32_test_variant==4?13:0;}
int32_t __cdecl c_setSS(uint16_t value) {mvdm_host_wow32_test_ss_value=value;return 0;}
BOOL WINAPI wow_user_worker_active(void) {return mvdm_host_wow32_test_active;}
__declspec(noreturn) void WINAPI compat_wow_user_native_call_failed(const char *stage,DWORD error)
{
    if(strcmp(stage,"callback control") || error!=ERROR_INVALID_ADDRESS)++mvdm_host_wow32_test_errors;
    RaiseException(0xe4470005,0,0,NULL);ExitProcess(91);
}
PVOID FASTCALL GetPModeVDMPointerAssert(DWORD address)
{
    ++mvdm_host_wow32_test_resolutions;
    if(mvdm_host_wow32_test_resolutions==1)
        mvdm_host_wow32_test_expected_callback=((mvdm_host_wow32_test_task.cStackAlloc16==0?mvdm_host_wow32_test_task.vpStack:mvdm_host_wow32_test_task.vpCBStack)-sizeof(CBVDMFRAME))&~1u;
    if(mvdm_host_wow32_test_resolutions==mvdm_host_wow32_test_fail_at)RaiseException(0xe4470002,0,0,NULL);
    switch(mvdm_host_wow32_test_resolutions){
    case 1:if(address!=mvdm_host_wow32_test_source_stack)++mvdm_host_wow32_test_errors;return mvdm_host_wow32_test_caller;
    case 2:
        if(address!=mvdm_host_wow32_test_expected_callback)++mvdm_host_wow32_test_errors;
        return mvdm_host_wow32_test_outbound;
    case 3:if(address!=mvdm_host_wow32_test_return_stack)++mvdm_host_wow32_test_errors;return mvdm_host_wow32_test_returned;
    default:++mvdm_host_wow32_test_errors;RaiseException(0xe4470003,0,0,NULL);return NULL;
    }
}
void __cdecl host_simulate(void)
{
    fixture_old_simulate();
    if(mvdm_host_wow32_test_fail_at==4){
        mvdm_host_wow32_test_cs_value=0x3347;mvdm_host_wow32_test_pe_value=0;mvdm_host_wow32_test_vm_value=1;mvdm_host_wow32_test_cpl_value=0;mvdm_host_wow32_test_shared_change=0xabcddcba;
        if(mvdm_host_wow32_test_variant==2){mvdm_host_wow32_test_task.dwFlags|=TDF_IGNOREINPUT;mvdm_host_wow32_test_task.cStackAlloc16=0;}
        if(mvdm_host_wow32_test_variant==3)mvdm_host_wow32_test_active=FALSE;
        SetLastError(0x7281);RaiseException(0xe4470002,0,0,NULL);
    }
}
static void mvdm_host_wow32_test_reset_abort(BOOL reserved)
{
    mvdm_host_wow32_test_protect(mvdm_host_wow32_test_caller,PAGE_READWRITE);mvdm_host_wow32_test_protect(mvdm_host_wow32_test_outbound,PAGE_READWRITE);
    ZeroMemory(&mvdm_host_wow32_test_task,sizeof(mvdm_host_wow32_test_task));ZeroMemory(mvdm_host_wow32_test_caller,sizeof(*mvdm_host_wow32_test_caller));
    ZeroMemory(mvdm_host_wow32_test_outbound,sizeof(*mvdm_host_wow32_test_outbound));ZeroMemory(mvdm_host_wow32_test_returned,sizeof(*mvdm_host_wow32_test_returned));
    mvdm_host_wow32_test_task.vpStack=mvdm_host_wow32_test_source_stack;mvdm_host_wow32_test_task.htask16=0x1237;
    mvdm_host_wow32_test_task.vpCBStack=reserved?mvdm_host_wow32_test_source_stack-0x100:0;
    mvdm_host_wow32_test_task.dwFlags=reserved?TDF_FORCETASKEXIT:0;
    mvdm_host_wow32_test_task.cStackAlloc16=reserved?1:0;
    mvdm_host_wow32_test_caller->wTDB=mvdm_host_wow32_test_task.htask16;mvdm_host_wow32_test_caller->wLocalBP=0x5678;
    mvdm_host_wow32_test_resolutions=mvdm_host_wow32_test_simulations=mvdm_host_wow32_test_errors=mvdm_host_wow32_test_variant=0;mvdm_host_wow32_test_active=TRUE;mvdm_host_wow32_test_shared_change=0;
    mvdm_host_wow32_test_ss_value=HIWORD(mvdm_host_wow32_test_source_stack);mvdm_host_wow32_test_sp_value=LOWORD(mvdm_host_wow32_test_source_stack);mvdm_host_wow32_test_ip_value=0x1111;mvdm_host_wow32_test_cs_value=0x2467;
    mvdm_host_wow32_test_pe_value=1;mvdm_host_wow32_test_vm_value=0;mvdm_host_wow32_test_cpl_value=3;
}
static int mvdm_host_wow32_test_abort_filter(DWORD code)
{
    if(code!=0xe4470002 && code!=0xe4470005)return EXCEPTION_CONTINUE_SEARCH;
    if(mvdm_host_wow32_test_fail_at==1){
        /* A native first-pass modal filter can service another task before
         * this original call's finally, even before its first resolver ends. */
        mvdm_host_wow32_test_cs_value=0x3347;mvdm_host_wow32_test_ip_value=0x9999;mvdm_host_wow32_test_pe_value=0;mvdm_host_wow32_test_vm_value=1;mvdm_host_wow32_test_cpl_value=0;
        mvdm_host_wow32_test_ss_value=HIWORD(mvdm_host_wow32_test_return_stack);mvdm_host_wow32_test_sp_value=LOWORD(mvdm_host_wow32_test_return_stack);
        mvdm_host_wow32_test_shared_change=0xabcddcba;SetLastError(0x7281);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}
static int mvdm_host_wow32_test_abort_case(const char *name)
{
    BOOL reserved=strstr(name,"reserved")!=NULL;
    VPVOID old_cursor;DWORD old_flags,output=0xdeadbeef,exception=0;PARM16 args={0};
    mvdm_host_wow32_test_reset_abort(reserved);old_cursor=mvdm_host_wow32_test_task.vpCBStack;old_flags=mvdm_host_wow32_test_task.dwFlags;
    mvdm_host_wow32_test_fail_at=strstr(name,"first")?1u:strstr(name,"prep")?2u:strstr(name,"return")?3u:4u;
    if(!strcmp(name,"teardown"))mvdm_host_wow32_test_variant=2;
    if(!strcmp(name,"terminal"))mvdm_host_wow32_test_variant=3;
    if(!strcmp(name,"selector"))mvdm_host_wow32_test_variant=4;
    __try {if(!CallBack16(RET_ENUMWINDOWPROC,&args,0x15070020,&output))++mvdm_host_wow32_test_errors;}
    __except(mvdm_host_wow32_test_abort_filter(GetExceptionCode())){exception=GetExceptionCode();}
    if(mvdm_host_wow32_test_callback_scopes)goto wrong;
    if(mvdm_host_wow32_test_variant==3){
        void *inaccessible=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_NOACCESS);
        if(!inaccessible)goto wrong;
        /* Terminal check must precede even reading the control record. */
        if(wow_callback_control_restore(inaccessible,mvdm_host_wow32_test_source_stack))goto wrong;
        VirtualFree(inaccessible,0,MEM_RELEASE);
        if(exception!=0xe4470002 || mvdm_host_wow32_test_active || mvdm_host_wow32_test_ip_value!=0x9999 || mvdm_host_wow32_test_cs_value!=0x3347 ||
                mvdm_host_wow32_test_pe_value || mvdm_host_wow32_test_vm_value!=1 || mvdm_host_wow32_test_cpl_value || mvdm_host_wow32_test_task.vpCBStack!=mvdm_host_wow32_test_expected_callback)goto wrong;
    }else if(mvdm_host_wow32_test_variant==4){
        if(exception!=0xe4470005 || output!=0xdeadbeef || mvdm_host_wow32_test_errors)goto wrong;
    }else{
        DWORD expected_flags=mvdm_host_wow32_test_variant==2?old_flags|TDF_IGNOREINPUT:old_flags;
        if(exception!=0xe4470002 || mvdm_host_wow32_test_errors || output!=0xdeadbeef ||
                mvdm_host_wow32_test_task.vpStack!=mvdm_host_wow32_test_source_stack || mvdm_host_wow32_test_task.vpCBStack!=old_cursor || mvdm_host_wow32_test_task.dwFlags!=expected_flags ||
                mvdm_host_wow32_test_task.cStackAlloc16!=(mvdm_host_wow32_test_variant==2?0:(reserved?1:0)) ||
                mvdm_host_wow32_test_ss_value!=HIWORD(mvdm_host_wow32_test_source_stack) || mvdm_host_wow32_test_sp_value!=LOWORD(mvdm_host_wow32_test_source_stack) || mvdm_host_wow32_test_ip_value!=0x1111 ||
                mvdm_host_wow32_test_cs_value!=0x2467 || mvdm_host_wow32_test_pe_value!=1 || mvdm_host_wow32_test_vm_value || mvdm_host_wow32_test_cpl_value!=3 ||
                ((mvdm_host_wow32_test_fail_at==1 || mvdm_host_wow32_test_fail_at==4) && (mvdm_host_wow32_test_shared_change!=0xabcddcba || GetLastError()!=0x7281)))goto wrong;
    }
    printf("CALLBACK_ABORT_OK name=%s resolve=%u simulate=%u\n",name,mvdm_host_wow32_test_resolutions,mvdm_host_wow32_test_simulations);return 0;
wrong:
    printf("CALLBACK_ABORT_WRONG name=%s logical=%08lx cursor=%08lx flags=%08lx cpu=%04x:%04x code=%04x:%04x mode=%ld/%ld/%ld exception=%08lx errors=%u\n",
        name,mvdm_host_wow32_test_task.vpStack,mvdm_host_wow32_test_task.vpCBStack,mvdm_host_wow32_test_task.dwFlags,mvdm_host_wow32_test_ss_value,mvdm_host_wow32_test_sp_value,mvdm_host_wow32_test_cs_value,mvdm_host_wow32_test_ip_value,
        (long)mvdm_host_wow32_test_pe_value,(long)mvdm_host_wow32_test_vm_value,(long)mvdm_host_wow32_test_cpl_value,exception,mvdm_host_wow32_test_errors);return 1;
}
int __cdecl main(int argc,char **argv)
{
    int result=0;unsigned i;
    mvdm_host_wow32_test_callback_binding.thread=(struct compat_wow_task_order_thread *)&mvdm_host_wow32_test_task;
    const char *cases[]={"first-init","first-reserved","prep-init","prep-reserved","return-init","return-reserved",
        "live-init","live-reserved","teardown","terminal","selector"};
    if(argc!=2 || !strcmp(argv[1],"--verify"))
        return fixture_original_four();
    if(!strcmp(argv[1],"--verify-all")) {
        result = fixture_original_four();
        if(result) return result;
    }
    mvdm_host_wow32_test_caller=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    mvdm_host_wow32_test_outbound=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    mvdm_host_wow32_test_returned=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!mvdm_host_wow32_test_caller || !mvdm_host_wow32_test_outbound || !mvdm_host_wow32_test_returned)return 1;
    mvdm_host_wow32_test_teb.WOW32Reserved=&mvdm_host_wow32_test_task;
    {
        PARM16 args={0};
        VPVOID output=0xdeadbeef;
        BOOL caught=FALSE;
        mvdm_host_wow32_test_reset_abort(FALSE);
        mvdm_host_wow32_test_variant=5;
        __try { (void)CallBack16(RET_ENUMWINDOWPROC,&args,0x15070020,&output); }
        __except(GetExceptionCode()==0xe4470002 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { caught=TRUE; }
        if(!caught || mvdm_host_wow32_test_callback_scopes || output!=0xdeadbeef || mvdm_host_wow32_test_cs_value!=0x3347 || mvdm_host_wow32_test_resolutions || mvdm_host_wow32_test_simulations) return 96;
    }
    if(!strcmp(argv[1],"--verify-abort") || !strcmp(argv[1],"--verify-all"))
        for(i=0;i<ARRAYSIZE(cases);++i)result|=mvdm_host_wow32_test_abort_case(cases[i]);
    else if(!strncmp(argv[1],"--abort-",8))result=mvdm_host_wow32_test_abort_case(argv[1]+8);
    else result=2;
    VirtualFree(mvdm_host_wow32_test_caller,0,MEM_RELEASE);VirtualFree(mvdm_host_wow32_test_outbound,0,MEM_RELEASE);VirtualFree(mvdm_host_wow32_test_returned,0,MEM_RELEASE);
    return result;
}
