#pragma once
#include "../runtime/thread_lifecycle_interface.h"
typedef void (__cdecl *OPENNT_VOID_CDECL_PARAMETER_THREAD_START_ROUTINE)(void *);
typedef DWORD (__cdecl *compat_runtime_guest_entry)(PVOID);
#include "lib-win32/thread/thread_interface.h"
HANDLE __cdecl compat_runtime_create_thread_named(LPSECURITY_ATTRIBUTES,SIZE_T,lib_win32_thread_entry,void *,DWORD,PDWORD,const char *);
static inline HANDLE compat_runtime_create_winapi_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T size,LPTHREAD_START_ROUTINE proc,PVOID ctx,DWORD flags,PDWORD id,PCSTR tag)
{ return compat_runtime_create_thread_named(sa,size,(lib_win32_thread_entry){.winapi_entry=proc},ctx,flags,id,tag); }
static inline HANDLE compat_runtime_create_cdecl_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T size,compat_runtime_guest_entry proc,PVOID ctx,DWORD flags,PDWORD id,PCSTR tag)
{ return compat_runtime_create_thread_named(sa,size,(lib_win32_thread_entry){.cdecl_entry=proc},ctx,flags,id,tag); }
static inline HANDLE compat_runtime_create_void_cdecl_parameter_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T size,OPENNT_VOID_CDECL_PARAMETER_THREAD_START_ROUTINE proc,PVOID ctx,DWORD flags,PDWORD id,PCSTR tag)
{ return compat_runtime_create_thread_named(sa,size,(lib_win32_thread_entry){.void_parameter_entry=proc},ctx,flags,id,tag); }
#define opennt_create_void_cdecl_parameter_thread(sa,n,fn,a,flags,id) compat_runtime_create_void_cdecl_parameter_thread_named(sa,n,fn,a,flags,id,#fn)
#if defined(VDMREDIR_DLL) && !defined(__cplusplus)
extern void __cdecl VrDlcWorkerThread(void *);
static inline DWORD __cdecl redir_dlc_start(void *arg) {
    VrDlcWorkerThread(arg);
    return 0;
}
#define CreateThread(sa,n,fn,arg,flags,id) compat_runtime_create_cdecl_thread_named(sa,n,\
    _Generic((fn),LPTHREAD_START_ROUTINE:redir_dlc_start,default:(fn)),arg,flags,id,#fn)
#elif defined(CCPU) && !defined(__cplusplus)
#define CreateThread(sa,n,fn,arg,flags,id) _Generic((fn),LPTHREAD_START_ROUTINE:compat_runtime_create_winapi_thread_named,default:compat_runtime_create_cdecl_thread_named)(sa,n,fn,arg,flags,id,#fn)
#endif
