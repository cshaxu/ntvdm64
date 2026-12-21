#pragma once
#include "thread_lifecycle.h"
typedef void (__cdecl *OPENNT_VOID_CDECL_PARAMETER_THREAD_START_ROUTINE)(void *);
typedef DWORD (__cdecl *guest_entry)(PVOID);
HANDLE opennt_create_void_cdecl_parameter_thread_named(LPSECURITY_ATTRIBUTES,SIZE_T,OPENNT_VOID_CDECL_PARAMETER_THREAD_START_ROUTINE,void *,DWORD,PDWORD,const char *);
HANDLE opennt_create_cdecl_thread_named(LPSECURITY_ATTRIBUTES,SIZE_T,guest_entry,void *,DWORD,PDWORD,const char *);
HANDLE opennt_create_winapi_thread_named(LPSECURITY_ATTRIBUTES,SIZE_T,LPTHREAD_START_ROUTINE,void *,DWORD,PDWORD,const char *);
#define opennt_create_void_cdecl_parameter_thread(sa,n,fn,a,flags,id) opennt_create_void_cdecl_parameter_thread_named(sa,n,fn,a,flags,id,#fn)
#if defined(VDMREDIR_DLL) && !defined(__cplusplus)
/* The only cast thread in VDMREDIR is a VOID cdecl entry. */
static inline DWORD __cdecl redir_dlc_start(void *context)
{
    extern void __cdecl VrDlcWorkerThread(void *);
    VrDlcWorkerThread(context);
    return 0;
}
#define CreateThread(sa,n,fn,arg,flags,id) opennt_create_cdecl_thread_named(sa,n,\
    _Generic((fn),LPTHREAD_START_ROUTINE:redir_dlc_start,default:(fn)),arg,flags,id,#fn)
#elif defined(CCPU) && !defined(__cplusplus)
#define CreateThread(sa,n,fn,arg,flags,id) _Generic((fn),LPTHREAD_START_ROUTINE:opennt_create_winapi_thread_named,default:opennt_create_cdecl_thread_named)(sa,n,fn,arg,flags,id,#fn)
#endif
