#include "../xp-abi/nt.h"
#include "compat/runtime/thread_context_interface.h"
#include "compat/include/host_context.h"
#include "compat/include/thread_start_compat.h"
#undef NtCurrentTeb
#undef CreateThread
#undef ExitThread

static __declspec(thread) guest_teb_view compat_runtime_local_teb;
static __declspec(thread) WCHAR compat_runtime_unicode[MAX_PATH+1];
guest_teb_view *compat_runtime_guest_current_teb(void)
{
    if(!compat_runtime_local_teb.StaticUnicodeBuffer){
        PTEB native=NtCurrentTeb();
        compat_runtime_local_teb.NtTib=*(PNT_TIB)native;
        compat_runtime_local_teb.ProcessEnvironmentBlock=native->ProcessEnvironmentBlock;
        compat_runtime_local_teb.ClientId.UniqueProcess=ULongToHandle(GetCurrentProcessId());
        compat_runtime_local_teb.ClientId.UniqueThread=ULongToHandle(GetCurrentThreadId());
        compat_runtime_local_teb.StaticUnicodeBuffer=compat_runtime_unicode;
        compat_runtime_local_teb.StaticUnicodeString=(UNICODE_STRING){0,sizeof compat_runtime_unicode,compat_runtime_unicode};
    }
    return &compat_runtime_local_teb;
}
compat_runtime_support_teb_ptr NTAPI compat_runtime_current_teb(void){return compat_runtime_guest_current_teb();}
NTSTATUS NTAPI compat_runtime_support_oem_to_unicode(PUNICODE_STRING dest,PCOEM_STRING src,BOOLEAN alloc)
{
    if(!alloc && dest==&compat_runtime_guest_current_teb()->StaticUnicodeString)
        *dest=(UNICODE_STRING){0,sizeof compat_runtime_unicode,compat_runtime_unicode};
    return RtlOemStringToUnicodeString(dest,src,alloc);
}
static int compat_runtime_ready;
int compat_runtime_thread_initialize(void){compat_runtime_ready=1;return compat_runtime_ready;}
static int compat_runtime_attach_guest(void *ctx,const char *tag)
{ return compat_worker_host_thread_bind(ctx,COMPAT_WORKER_HOST_THREAD_ORIGINAL_WORKER,tag); }
static void compat_runtime_detach_guest(void)
{
    compat_host_context *ctx=compat_host_context_current();
    if(ctx && !compat_worker_host_thread_finish(ctx))TerminateProcess(GetCurrentProcess(),0xc0000420);
}
void WINAPI compat_runtime_exit_thread(DWORD code)
{
    compat_runtime_detach_guest();
    ExitThread(code);
}
HANDLE __cdecl compat_runtime_create_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T stack,lib_win32_thread_entry proc,
    PVOID arg,DWORD flags,PDWORD tid,PCSTR tag)
{
    if(!compat_runtime_ready && (proc.winapi_entry || proc.cdecl_entry || proc.void_parameter_entry)){
        SetLastError(ERROR_INVALID_STATE);
        return NULL;
    }
    lib_win32_thread_start request={proc,arg,compat_host_context_current(),tag,compat_runtime_attach_guest,compat_runtime_detach_guest};
    return lib_win32_thread_create(sa,stack,&request,flags,tid);
}
#ifndef _WIN64
C_ASSERT(FIELD_OFFSET(compat_runtime_support_teb,WOW32Reserved)==0x3c);
C_ASSERT(FIELD_OFFSET(PEB,Reserved4)+2*sizeof(PVOID)==0x1c);
compat_runtime_support_peb_ptr NTAPI NtCurrentPeb(void)
{
    static __declspec(thread) compat_runtime_support_peb block;
    PPEB native=NtCurrentTeb()->ProcessEnvironmentBlock;
    block=(compat_runtime_support_peb){native->ProcessParameters,GetProcessHeap(),native->Reserved4[2],
        GetModuleHandleW(NULL),native->SessionId};
    return &block;
}
#endif
