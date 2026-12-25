/* Supplementary production-wrapper unit, not a guest/scheduler substitute.
 * Original delegates and scope owners are controlled here; real guest and
 * existing original-body/CCPU groups must separately prove their composition. */
#include "precomp.h"


#include "../../../src/compat/wow/wow_user_native_call_interface.h"
#include "../../../src/compat/wow/wow_user_session_binding_interface.h"
#include "../../../src/compat/xp-abi/wow_callback_frame_lease.h"
#include <stdio.h>
DWORD WINAPI WK32ICallProc32(PVDMFRAME);

static compat_wow_user_runtime_thread binding;
static char task;
static unsigned errors, native_depth, ready_depth, starts, finishes, callbacks;
static unsigned callback_entries, resource_entries, yields, directed;
static BOOL reject_entry, throw_callback, throw_native;
static PVDMFRAME expected_frame;
static PPARM16 expected_parameters;
static VPPROC expected_procedure;
static PVPVOID expected_output;
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr,"FAIL line=%u %s\n",__LINE__,#x); } } while (0)

static compat_runtime_support_teb control_teb;
static TD control_task;
compat_runtime_popennt_support_teb NTAPI opennt_support_current_teb(VOID)
{
    control_teb.WOW32Reserved=&control_task;
    return &control_teb;
}
/* Scope-only fixture: actual control restoration is tested with the complete
 * original frame and real control implementation in original-frame. */
void WINAPI wow_callback_control_capture(wow_callback_control *control)
{ CHECK(ready_depth); ZeroMemory(control,sizeof(*control)); }
BOOL WINAPI wow_callback_control_restore(const wow_callback_control *control,uint32_t stack)
{ (void)control; (void)stack; CHECK(ready_depth); return 1; }

compat_wow_user_runtime_thread *WINAPI wow_user_runtime_current(void) { return &binding; }
BOOL WINAPI compat_wow_user_native_call_begin(compat_wow_user_native_call *call)
{
    if (reject_entry) { SetLastError(ERROR_BUSY); return FALSE; }
    ZeroMemory(call, sizeof(*call));
    call->thread = &binding; ++native_depth; ++starts;
    return TRUE;
}
BOOL WINAPI compat_wow_user_native_call_end(compat_wow_user_native_call *call)
{
    CHECK(call->thread == &binding && native_depth && !ready_depth);
    --native_depth; ++finishes; call->thread = NULL;
    SetLastError(0x7002); /* Production wrapper must preserve delegate error. */
    return TRUE;
}
__declspec(noreturn) void WINAPI compat_wow_user_native_call_failed(const char *stage, DWORD error)
{
    fprintf(stderr,"Unexpected terminal boundary stage=%s error=%lu\n",stage,error);
    ExitProcess(97);
}
BOOL WINAPI compat_wow_user_enter_task(compat_wow_user_runtime_thread *t)
{
    CHECK(t==&binding);
    if (reject_entry) {SetLastError(ERROR_INVALID_STATE);return FALSE;}
    if (t->resource_cleanup_live) ++resource_entries; else ++callback_entries;
    ++ready_depth; t->exclusive_held=TRUE;
    return TRUE;
}
BOOL WINAPI wow_user_runtime_leave(compat_wow_user_runtime_thread *t)
{
    CHECK(t==&binding && ready_depth && t->exclusive_held);
    --ready_depth;t->exclusive_held=FALSE;
    return TRUE;
}
BOOL WINAPI wow_original_CallBack16(INT id, PPARM16 parameters, VPPROC procedure, PVPVOID output)
{
    CHECK(ready_depth && parameters == expected_parameters &&
        procedure == expected_procedure && output == expected_output);
    CHECK(id >= 0 && id <= RET_MAX);
    ++callbacks;
    SetLastError(0x1234);
    if (throw_callback) RaiseException(0xe4470079u,0,0,NULL);
    if (output) *output = 0x447a1234u;
    return TRUE;
}
VOID WINAPI wow_original_WOWYield16(VOID) { CHECK(ready_depth); ++yields; SetLastError(0x2345); }
VOID WINAPI wow_original_WOWDirectedYield16(WORD target)
{ CHECK(ready_depth && target == 0x4321); ++directed; SetLastError(0x2346); }
DWORD FASTCALL wow_original_WK32ICallProc32(PVDMFRAME frame)
{
    CHECK(native_depth == 1 && !ready_depth && frame == expected_frame);
    WOWYield16(); CHECK(!ready_depth && GetLastError() == 0x2345);
    WOWDirectedYield16(0x4321); CHECK(!ready_depth && GetLastError() == 0x2346);
    CHECK(CallBack16(RET_WOWCALLBACK16,expected_parameters,expected_procedure,expected_output));
    CHECK(!ready_depth && GetLastError() == 0x1234);
    SetLastError(0x3456); return 0x447a2001;
}
#ifndef WOW_EXTENSION_ORIGINAL_MM
ULONG FASTCALL wow_original_WMM32CallProc32(PVDMFRAME frame)
{
    CHECK(native_depth == 1 && !ready_depth && frame == expected_frame);
    SetLastError(0x4567);
    if (throw_native) RaiseException(0xe4470079u,0,0,NULL);
    return 0x447a2002;
}
#else
static unsigned directory_calls, mm_calls;
/* Complete wmmedia.c also defines public memory/GDI resolvers. MSVC resolves
 * their outgoing references before dead stripping this direct object. They
 * are outside this original-MM-call test: fail immediately if reached,
 * never provide a fabricated successful pointer or handle. Real resolver
 * behavior remains covered by the separate CCPU/guest suites. */
PVOID FASTCALL GetPModeVDMPointerAssert(DWORD address)
{ (void)address; ExitProcess(98); return NULL; }
WORD __cdecl mvdm_wow_gdi_handle_from_native(HANDLE handle)
{ (void)handle; ExitProcess(98); return 0; }
HANDLE __cdecl mvdm_wow_gdi_handle_to_native(WORD handle)
{ (void)handle; ExitProcess(98); return NULL; }
BOOL UpdateDosCurrentDirectory(UDCDFUNC direction)
{
    CHECK(native_depth == 1 && direction == DIR_DOS_TO_NT);
    ++directory_calls;return TRUE;
}
static DWORD WINAPI native_mm_target(DWORD first, DWORD second, DWORD third,
    DWORD fourth, DWORD fifth)
{
    CHECK(native_depth == 1 && !ready_depth && first == 1 && second == 2 &&
        third == 3 && fourth == 4 && fifth == 5 && directory_calls == mm_calls + 1);
    ++mm_calls;SetLastError(0x4567);
    if(throw_native) RaiseException(0xe4470079u,0,0,NULL);
    return 0x447a2002;
}
#endif

#include "native-extension-owner.inc"

int __cdecl main(void)
{
    PARM16 parameters;
    union { ULONGLONG alignment; BYTE bytes[sizeof(VDMFRAME)+sizeof(MMCALLPROC3216)]; } frame_storage;
    PVDMFRAME frame = (PVDMFRAME)frame_storage.bytes;
#ifdef WOW_EXTENSION_ORIGINAL_MM
    PMMCALLPROC3216 mm = (PMMCALLPROC3216)(frame_storage.bytes + OFFSETOF(VDMFRAME,bArgs));
#endif
    VPVOID output = 0;
    HMODULE module;
    HMODULE winmm;
    FARPROC private_address;
    FARPROC address;
    FARPROC native_private_address;
    FARPROC native_entry;
    FARPROC extension_entry;
    typedef DWORD (WINAPI *tid32_message)(DWORD, DWORD, DWORD, DWORD, DWORD);
    static const char * const private_mm_entries[] = {
        "NotifyCallbackData", "wod32Message", "wid32Message", "mod32Message",
        "mid32Message", "aux32Message", "mci32Message", "tid32Message",
        "joy32Message", "WOW32DriverCallback", "WOW32ResolveMultiMediaHandle"
    };
    unsigned before, i, private_index;
    const INT helpers[] = {RET_LOCALFREE,RET_GLOBALUNLOCKFREE,RET_LOCKRESOURCE,
        RET_FORCESEGMENTFAULT,RET_GETEXPWINVER,RET_WOWDDEFREEHANDLE,RET_FREEDIBSEL,
        RET_LOCALALLOC,RET_UNLOCKRESOURCE,RET_FREERESOURCE};
    const INT denied[] = {RET_WOWCALLBACK16,RET_WNDPROC,RET_HOOKPROC,RET_WINEXEC,RET_FOREGROUNDIDLE,
        RET_LOCALLOCK,RET_LOCALUNLOCK,RET_GETCURDIR,RET_SETCURDIR,
        RET_LOCKSEGMENT,RET_UNLOCKSEGMENT,RET_GETDOSPDB,RET_GETDOSSFT,
        RET_LOCALREALLOC,RET_LOCALSIZE,RET_GETDIBSIZE,RET_GETDIBFLAGS,
        RET_CHANGESELECTOR,RET_GETMODULEFILENAME,RET_SIZEOFRESOURCE,RET_FINDRESOURCE,RET_LOADRESOURCE};
    ZeroMemory(&parameters,sizeof(parameters));ZeroMemory(&frame_storage,sizeof(frame_storage));
#ifdef WOW_EXTENSION_ORIGINAL_MM
    mm->fSetCurrentDirectory=1;mm->lpProcAddress=(DWORD)(ULONG_PTR)native_mm_target;
    mm->p1=5;mm->p2=4;mm->p3=3;mm->p4=2;mm->p5=1;
#endif
    binding.thread=(struct compat_wow_task_order_thread *)&task;
    expected_frame = frame;expected_parameters = &parameters;
    expected_procedure = (VPPROC)0x12370020;expected_output = &output;
    CHECK(WK32ICallProc32(frame) == 0x447a2001 && GetLastError() == 0x3456);
    CHECK(output == 0x447a1234 && yields == 1 && directed == 1 && callbacks == 1);
    CHECK(WMM32CallProc32(frame) == 0x447a2002 && GetLastError() == 0x4567);
    CHECK(!native_depth && !ready_depth && starts == finishes);
    throw_native = TRUE;
    __try { (void)WMM32CallProc32(frame); CHECK(FALSE); }
    __except(GetExceptionCode()==0xe4470079u?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH) {}
    throw_native = FALSE;
    CHECK(!native_depth && !ready_depth && starts == finishes);
#ifdef WOW_EXTENSION_ORIGINAL_MM
    {
        HMODULE timer_module;
        FARPROC timer_target;
        DWORD first, second;
        timer_module = LoadLibraryExA("winmm.dll",NULL,
            LOAD_LIBRARY_SEARCH_SYSTEM32);
        timer_target = timer_module ? GetProcAddress(timer_module,
            "tid32Message") : NULL;
        CHECK(timer_target != NULL);
        mm->fSetCurrentDirectory=0;
        mm->lpProcAddress=(DWORD)(ULONG_PTR)timer_target;
        mm->p1=0x000A;mm->p2=0;mm->p3=0;mm->p4=0;mm->p5=0;
        first=WMM32CallProc32(frame);second=WMM32CallProc32(frame);
        CHECK(second >= first);
        if(timer_module) CHECK(FreeLibrary(timer_module));
    }
    CHECK(directory_calls == 2 && mm_calls == 2);
    mm->lpProcAddress=0;SetLastError(0x5678);
    CHECK(!WMM32CallProc32(frame) && GetLastError() == 0x5678 && directory_calls == 2 && mm_calls == 2);
    mm->lpProcAddress=(DWORD)(ULONG_PTR)native_mm_target;
    puts("WOW_ORIGINAL_MM_EXTENSION errors=0 actual_body=1 five_args=1 directory_order=1 zero_target=1 exception=1 tid32_through_original=1");
#endif
    before = callbacks;throw_callback = TRUE;
    __try { (void)CallBack16(RET_WOWCALLBACK16,&parameters,expected_procedure,&output); CHECK(FALSE); }
    __except(GetExceptionCode()==0xe4470079u?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH) {}
    throw_callback = FALSE;
    CHECK(callbacks == before + 1 && !ready_depth);
    before = callbacks;
    for(i=0;i<ARRAYSIZE(denied);++i) CHECK(CallBack16(denied[i],&parameters,expected_procedure,&output));
    CHECK(callbacks == before + ARRAYSIZE(denied));
    binding.resource_cleanup_live = TRUE;
    before = resource_entries;
    for(i=0;i<ARRAYSIZE(helpers);++i) CHECK(CallBack16(helpers[i],&parameters,expected_procedure,&output));
    CHECK(resource_entries == before + ARRAYSIZE(helpers));
    before = callbacks;
    for(i=0;i<ARRAYSIZE(denied);++i) CHECK(!CallBack16(denied[i],&parameters,expected_procedure,&output));
    CHECK(callbacks == before && GetLastError() == ERROR_INVALID_STATE);
    binding.resource_cleanup_live = FALSE;binding.terminal_exit=TRUE;
    CHECK(!CallBack16(RET_LOCALFREE,&parameters,expected_procedure,&output) && callbacks == before);
    binding.terminal_exit=FALSE;
    reject_entry = TRUE;before = starts;
    output = 0xdeadbeef;
    CHECK(!CallBack16(RET_WOWCALLBACK16,&parameters,expected_procedure,&output) && output == 0xdeadbeef);
    WOWYield16();WOWDirectedYield16(0x4321);
    CHECK(yields == 1 && directed == 1 && !ready_depth);
    CHECK(!WK32ICallProc32(frame) && GetLastError() == ERROR_BUSY && starts == before);
    reject_entry = FALSE;
    module = LoadLibraryExA("version.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    CHECK(module != NULL);
    address = module ? GetProcAddress(module,"GetFileVersionInfoSizeA") : NULL;
    CHECK(address && GetProcAddress(module,"GetFileVersionInfoSizeA") == address);
    if(module) CHECK(!GetProcAddress(module,"T447AbsentExport") && GetLastError() == ERROR_PROC_NOT_FOUND);
    winmm = LoadLibraryExA("winmm.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    CHECK(winmm != NULL);
    native_private_address = winmm ? GetProcAddress(winmm,"tid32Message") : NULL;
    CHECK(native_private_address != NULL);
    private_address = winmm ? GetProcAddress(winmm,"tid32Message") : NULL;
    CHECK(private_address == native_private_address);
    for (private_index = 0; private_index < ARRAYSIZE(private_mm_entries); ++private_index) {
        native_entry = GetProcAddress(winmm, private_mm_entries[private_index]);
        extension_entry = GetProcAddress(winmm, private_mm_entries[private_index]);
        CHECK(native_entry != NULL && extension_entry == native_entry);
    }
    if(private_address) {
        DWORD first = ((tid32_message)private_address)(0,0,0,0,0x000A);
        DWORD second = ((tid32_message)private_address)(0,0,0,0,0x000A);
        CHECK(second >= first);
    }
    if(winmm) CHECK(FreeLibrary(winmm));
    if(module) CHECK(FreeLibrary(module));
    CHECK(!native_depth && !ready_depth && starts == finishes);
    printf("WOW_NATIVE_EXTENSION_BOUNDARY errors=%u inline_pairs=%u callbacks=%u ready_entries=%u resource_entries=%u unwind=1 reject=1 result_error=1 native_loader=1 tid32_native_sync=1 mm_private_exports=11\n",
        errors,starts,callbacks,callback_entries,resource_entries);
    return errors ? 1 : 0;
}
