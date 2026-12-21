#include "wow_user_native_call.h"
#include "wow_user_session_binding.h"

typedef struct { LPTHREAD_START_ROUTINE fn; void *arg; } ThreadEntry;
HANDLE __cdecl opennt_create_cdecl_thread_named(LPSECURITY_ATTRIBUTES,SIZE_T,DWORD(__cdecl *)(PVOID),void *,DWORD,PDWORD,const char *);
static DWORD __cdecl start(PVOID p)
{
    ThreadEntry f=*(ThreadEntry*)p;
    LocalFree(p);
    return f.fn(f.arg);
}
HANDLE WINAPI opennt_create_winapi_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T n,LPTHREAD_START_ROUTINE fn,
    void *arg,DWORD flags,PDWORD id,const char *name)
{
    if(!fn){SetLastError(ERROR_INVALID_PARAMETER);return NULL;}
    ThreadEntry *f=LocalAlloc(LMEM_FIXED,sizeof(*f));
    if(!f)return NULL;
    *f=(ThreadEntry){fn,arg};
    HANDLE h=opennt_create_cdecl_thread_named(sa,n,start,f,flags,id,name);
    if(!h){DWORD e=GetLastError();LocalFree(f);SetLastError(e);}
    return h;
}
VOID WINAPI wow_original_task_retire_async(void);
VOID WINAPI WowOriginalFreeTask(void *);
VOID WINAPI W32FreeTask(PVOID p)
{
    wow_user_runtime_thread *t=wow_user_runtime_current();
    BOOL prior=t&&t->resource_cleanup_live;
    if(t)t->resource_cleanup_live=TRUE;
    __try{wow_original_task_retire_async();WowOriginalFreeTask(p);}
    __finally{if(t)t->resource_cleanup_live=prior;}
}
/* ConvertMenuItems16 stores a nonempty owner-draw label as a 16:16
 * value, without a terminating WCHAR. USER32 would walk into the next
 * item and retain a pointer to the temporary conversion buffer. */
static HMENU converted_menu(const WORD **cursor,BOOL popup)
{
    HMENU m=popup?CreatePopupMenu():CreateMenu();
    if(!m)return NULL;
    UINT flags;
    do{
        flags=*(*cursor)++;
        UINT_PTR id=(flags&MF_POPUP)?0:*(*cursor)++;
        LPCWSTR label=*cursor;
        if((flags&MF_OWNERDRAW)&&!*label){label=NULL;(*cursor)++;}
        else if(flags&MF_OWNERDRAW){
            label=(LPCWSTR)(UINT_PTR)*(const DWORD UNALIGNED *)label;
            *cursor+=2;
        }else *cursor+=lstrlenW(label)+1;
        HMENU child=NULL;
        if(flags&MF_POPUP){
            child=converted_menu(cursor,TRUE);
            if(!child){DestroyMenu(m);return NULL;}
            id=(UINT_PTR)child;
        }
        if(!AppendMenuW(m,flags&~MF_END,id,label)){
            if(child)DestroyMenu(child);
            DestroyMenu(m);return NULL;
        }
    }while(!(flags&MF_END));
    return m;
}
HMENU WINAPI wow_user_load_menu_indirect(const MENUTEMPLATE *menu)
{
    const WORD *header=(const WORD *)menu;
    if(!header)return NULL;
    if(header[0])return LoadMenuIndirectW(menu);
    const WORD *start=header+2+(header[1]+1)/2,*p=start;
    for(int levels=1;levels;){
        WORD flags=*p++;
        if(flags&MF_OWNERDRAW)return converted_menu(&start,FALSE);
        if(flags&MF_POPUP)++levels;
        else ++p;
        if(flags&MF_END)--levels;
        p+=lstrlenW(p)+1;
    }
    return LoadMenuIndirectW(menu);
}
ULONG __cdecl WOWSysErrorBox(LPSTR,LPSTR,USHORT,USHORT,USHORT);
ULONG __cdecl wow_user_sys_error_box(LPSTR title,LPSTR message,USHORT a,USHORT b,USHORT c3)
{
    wow_user_native_call call;
    DWORD error=GetLastError();
    if(!wow_user_native_call_begin(&call))wow_user_native_call_failed("hard-error-native-entry",GetLastError());
    __try {
        SetLastError(error);
        return WOWSysErrorBox(title,message,a,b,c3);
    } __finally {
        error=GetLastError();
        if(!wow_user_native_call_end(&call))wow_user_native_call_failed("hard-error-native-return",GetLastError());
        SetLastError(error);
    }
}
