#include "nt.h"
#include "compat/include/opennt_support_thread.h"
#include "compat/include/host_context.h"
#include "compat/include/thread_start_compat.h"
#undef NtCurrentTeb
#undef CreateThread
#undef ExitThread

static __declspec(thread) guest_teb_view local_teb;
static __declspec(thread) WCHAR unicode[MAX_PATH+1];
guest_teb_view *guest_current_teb(void)
{
    if(!local_teb.StaticUnicodeBuffer){
        PTEB native=NtCurrentTeb();
        local_teb.NtTib=*(PNT_TIB)native;
        local_teb.ProcessEnvironmentBlock=native->ProcessEnvironmentBlock;
        local_teb.ClientId.UniqueProcess=ULongToHandle(GetCurrentProcessId());
        local_teb.ClientId.UniqueThread=ULongToHandle(GetCurrentThreadId());
        local_teb.StaticUnicodeBuffer=unicode;
        local_teb.StaticUnicodeString=(UNICODE_STRING){0,sizeof unicode,unicode};
    }
    return &local_teb;
}
POPENNT_SUPPORT_TEB NTAPI opennt_support_current_teb(void){return guest_current_teb();}
NTSTATUS NTAPI opennt_support_oem_to_unicode(PUNICODE_STRING dest,PCOEM_STRING src,BOOLEAN alloc)
{
    if(!alloc && dest==&guest_current_teb()->StaticUnicodeString)
        *dest=(UNICODE_STRING){0,sizeof unicode,unicode};
    return RtlOemStringToUnicodeString(dest,src,alloc);
}
static int ready;
int opennt_thread_initialize(void){ready=1;return ready;}
static int attach_guest(void *ctx,const char *tag)
{ return compat_host_thread_bind(ctx,COMPAT_HOST_THREAD_ORIGINAL_WORKER,tag); }
static void detach_guest(void)
{
    compat_host_context *ctx=compat_host_context_current();
    if(ctx && !compat_host_thread_finish(ctx))TerminateProcess(GetCurrentProcess(),0xc0000420);
}
void WINAPI opennt_exit_thread(DWORD code)
{
    detach_guest();
    ExitThread(code);
}
HANDLE __cdecl opennt_create_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T stack,lib_win32_thread_entry proc,
    PVOID arg,DWORD flags,PDWORD tid,PCSTR tag)
{
    if(!ready && (proc.winapi_entry || proc.cdecl_entry || proc.void_parameter_entry)){
        SetLastError(ERROR_INVALID_STATE);
        return NULL;
    }
    lib_win32_thread_start request={proc,arg,compat_host_context_current(),tag,attach_guest,detach_guest};
    return lib_win32_thread_create(sa,stack,&request,flags,tid);
}
#ifndef _WIN64
C_ASSERT(FIELD_OFFSET(OPENNT_SUPPORT_TEB,WOW32Reserved)==0x3c);
C_ASSERT(FIELD_OFFSET(PEB,Reserved4)+2*sizeof(PVOID)==0x1c);
POPENNT_SUPPORT_PEB NTAPI NtCurrentPeb(void)
{
    static __declspec(thread) OPENNT_SUPPORT_PEB block;
    PPEB native=NtCurrentTeb()->ProcessEnvironmentBlock;
    block=(OPENNT_SUPPORT_PEB){native->ProcessParameters,GetProcessHeap(),native->Reserved4[2],
        GetModuleHandleW(NULL),native->SessionId};
    return &block;
}
#endif
