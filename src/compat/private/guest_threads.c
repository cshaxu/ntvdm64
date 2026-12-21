#include "nt.h"
#include "compat/include/thread_start_compat.h"
#include "compat/include/host_context.h"
#include "compat/include/opennt_support_thread.h"
#undef NtCurrentTeb
#undef CreateThread

guest_teb_view *guest_current_teb(void)
{
    static __declspec(thread) guest_teb_view view;
    static __declspec(thread) WCHAR buffer[MAX_PATH+1];
    if (!view.StaticUnicodeBuffer) {
        view.NtTib=*(PNT_TIB)NtCurrentTeb();
        view.StaticUnicodeBuffer=buffer;
        view.ProcessEnvironmentBlock=NtCurrentTeb()->ProcessEnvironmentBlock;
        view.ClientId.UniqueThread=ULongToHandle(GetCurrentThreadId());
        view.ClientId.UniqueProcess=ULongToHandle(GetCurrentProcessId());
        view.StaticUnicodeString=(UNICODE_STRING){0,sizeof(buffer),buffer};
    }
    return &view;
}
POPENNT_SUPPORT_TEB NTAPI opennt_support_current_teb(void){return guest_current_teb();}
NTSTATUS NTAPI opennt_support_oem_to_unicode(PUNICODE_STRING out,PCOEM_STRING text,BOOLEAN allocate)
{
    /* DEM may have rebound this descriptor to the guest's long-name buffer. */
    guest_teb_view *view=guest_current_teb();
    if(!allocate && out==&view->StaticUnicodeString)
        *out=(UNICODE_STRING){0,(MAX_PATH+1)*sizeof(WCHAR),view->StaticUnicodeBuffer};
    return RtlOemStringToUnicodeString(out,text,allocate);
}
#include "lib-win32/thread/thread.h"
#undef ExitThread
static int initialized;
int opennt_thread_initialize(void)
{
    initialized=1;
    return 1;
}
static int enter(void *owner,const char *source)
{ return compat_host_thread_bind(owner,COMPAT_HOST_THREAD_ORIGINAL_WORKER,source); }
static void finish(void)
{
    compat_host_context *h=compat_host_context_current();
    if (h && !compat_host_thread_finish(h)) TerminateProcess(GetCurrentProcess(),0xc0000420);
}
void WINAPI opennt_exit_thread(DWORD result)
{
    finish();
    ExitThread(result);
}
static HANDLE launch(LPSECURITY_ATTRIBUTES sa,SIZE_T n,win32_thread_entry entry,void *a,DWORD flags,PDWORD id,const char *name)
{
    win32_thread_hooks hooks={compat_host_context_current(),name,enter,finish};
    if (!entry.cdecl_entry && !entry.winapi_entry && !entry.void_parameter_entry) { SetLastError(ERROR_INVALID_PARAMETER); return NULL; }
    if (!initialized) { SetLastError(ERROR_INVALID_STATE); return NULL; }
    return win32_thread_create(sa,n,entry,a,flags,id,&hooks);
}
HANDLE opennt_create_winapi_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T n,LPTHREAD_START_ROUTINE f,void *a,DWORD flags,PDWORD id,const char *s)
{ return launch(sa,n,(win32_thread_entry){NULL,f,NULL,NULL},a,flags,id,s); }
HANDLE opennt_create_cdecl_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T n,guest_entry f,void *a,DWORD flags,PDWORD id,const char *s)
{ return launch(sa,n,(win32_thread_entry){f,NULL,NULL,NULL},a,flags,id,s); }
HANDLE opennt_create_void_cdecl_parameter_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T n,OPENNT_VOID_CDECL_PARAMETER_THREAD_START_ROUTINE f,void *a,DWORD flags,PDWORD id,const char *s)
{ return launch(sa,n,(win32_thread_entry){NULL,NULL,NULL,f},a,flags,id,s); }
#ifndef _WIN64 /* XP WOW32 PEB projection is used only by the x86 worker. */
C_ASSERT(FIELD_OFFSET(OPENNT_SUPPORT_TEB,WOW32Reserved)==0x3c);
C_ASSERT(FIELD_OFFSET(PEB,Reserved4)+2*sizeof(PVOID)==0x1c);
POPENNT_SUPPORT_PEB NTAPI NtCurrentPeb(void)
{
    static __declspec(thread) OPENNT_SUPPORT_PEB view;
    PPEB p=NtCurrentTeb()->ProcessEnvironmentBlock;
    view=(OPENNT_SUPPORT_PEB){p->ProcessParameters,GetProcessHeap(),p->Reserved4[2],
        GetModuleHandleW(NULL),p->SessionId};
    return &view;
}
#endif
