/* Execute the actual x86 entries, with an identity-only dispatch seam.
 * The production lifecycle fixture separately checks real window ownership. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "wow_window_procedure_entry.h"
#define WOW_WINDOW_PROC_TAG 0xc0000000u
static volatile LONG operations, allocations, protections, flushes, committed;
static LONG fail_at;
static BOOL inject(void)
{
    if (InterlockedIncrement(&operations) != fail_at) return FALSE;
    SetLastError(ERROR_NOT_ENOUGH_MEMORY); return TRUE;
}
static void *WINAPI allocate(HANDLE h, DWORD f, SIZE_T n)
{ return inject() ? NULL : HeapAlloc(h,f,n); }
static void *WINAPI allocate_code(void *p, SIZE_T n, DWORD a, DWORD f)
{
    void *value;
    if (inject()) return NULL;
    value=VirtualAlloc(p,n,a,f);
    if (value) { InterlockedIncrement(&allocations); InterlockedExchangeAdd(&committed,(LONG)n); }
    return value;
}
static BOOL WINAPI fixture_protect(void *p, SIZE_T n, DWORD f, DWORD *old)
{
    InterlockedIncrement(&protections);
    if (f != PAGE_EXECUTE_READ || inject()) return FALSE;
    return VirtualProtect(p,n,f,old);
}
static BOOL WINAPI flush(HANDLE h, const void *p, SIZE_T n)
{ InterlockedIncrement(&flushes); return !inject() && FlushInstructionCache(h,p,n); }
static BOOL WINAPI release_code(void *p, SIZE_T n, DWORD f)
{
    MEMORY_BASIC_INFORMATION info;
    BOOL result;
    VirtualQuery(p,&info,sizeof(info));
    result=VirtualFree(p,n,f);
    if (result) InterlockedExchangeAdd(&committed,-(LONG)info.RegionSize);
    return result;
}
#define HeapAlloc allocate
#define VirtualAlloc allocate_code
#define VirtualProtect fixture_protect
#define VirtualFree release_code
#define FlushInstructionCache flush
#ifndef WOW_ENTRY_OWNER_SOURCE
#define WOW_ENTRY_OWNER_SOURCE "compat/private/wow32/entries.c"
#endif
#include WOW_ENTRY_OWNER_SOURCE
#undef HeapAlloc
#undef VirtualAlloc
#undef VirtualProtect
#undef VirtualFree
#undef FlushInstructionCache
static WNDPROC saved_entry;
static DWORD WINAPI callback(HWND w, UINT m, UINT p, LONG l, DWORD target, PVOID v)
{
    (void)v;
    if (m == 42 && (DWORD)saved_entry(w,0,p,l) != WOW_WINDOW_PROC_TAG) ExitProcess(12);
    return target;
}
wow_user_runtime_thread *WINAPI wow_user_runtime_current(void){return NULL;}
BOOL WINAPI wow_user_enter_task(wow_user_runtime_thread *t){(void)t;return FALSE;}
BOOL WINAPI wow_user_runtime_leave(wow_user_runtime_thread *t){(void)t;return FALSE;}
__declspec(noreturn) void WINAPI wow_user_native_call_failed(const char *s,DWORD e){(void)s;(void)e;ExitProcess(16);}
PVOID WINAPI wow_window_words(HWND w,wow_window_borrow *b){(void)w;(void)b;return NULL;}
VOID WINAPI wow_window_words_release(wow_window_borrow *p){(void)p;}
BOOL WINAPI wow_dialog_init(HWND w){(void)w;return TRUE;}
BOOL wow_edit_notify(WPARAM w,LPARAM l){(void)w;(void)l;return FALSE;}
HWND WINAPI wow_user_window_public_guest_handle(HWND w){return w;}
static WNDPROC procedures[1024];
static ULONG targets;
static DWORD WINAPI concurrent(void *unused)
{
    ULONG i;
    (void)unused;
    for (i=0;i<targets;++i) {
        wow_window_dispatch_target target={WOW_WINDOW_PROC_TAG|i,callback,TRUE};
        WNDPROC p=wow_window_entry_for_guest(&target);
        if (!p) return 1;
        /* Publication through the shared factory must always deduplicate. */
        if (InterlockedCompareExchangePointer((PVOID volatile *)&procedures[i],(PVOID)p,NULL) != NULL &&
            procedures[i] != p) return 2;
    }
    return 0;
}
int __cdecl main(int argc, char **argv)
{
    ULONG i, round;
    HANDLE threads[8];
    LARGE_INTEGER frequency, start, end;
    wow_window_dispatch_target target={WOW_WINDOW_PROC_TAG,callback,TRUE}, decoded;
    if (argc >= 3) {
        if (argc == 4) {
            for (i=0;i<256;++i) {
                target.procedure=WOW_WINDOW_PROC_TAG|i;
                if (!wow_window_entry_for_guest(&target)) return 13;
            }
            target.procedure=WOW_WINDOW_PROC_TAG|256;
        }
        LONG before=committed;
        Page *prior=pages;
        fail_at=operations+atoi(argv[2]);
        if (wow_window_entry_for_guest(&target) || GetLastError()!=ERROR_NOT_ENOUGH_MEMORY) return 3;
        if (operations!=fail_at || committed!=before || pages!=prior) return 17;
        fail_at=0;
    }
    targets=argc>1 ? (ULONG)atoi(argv[1]) : 1024;
    if (!targets || targets>1024) return 4;
    QueryPerformanceFrequency(&frequency); QueryPerformanceCounter(&start);
    /* Concurrent creation exercises the miss/deduplication path too. */
    for (i=0;i<8;++i) { threads[i]=CreateThread(NULL,0,concurrent,NULL,0,NULL); if(!threads[i]) return 5; }
    if (WaitForMultipleObjects(8,threads,TRUE,30000)!=WAIT_OBJECT_0) return 6;
    for (i=0;i<8;++i) { DWORD code; GetExitCodeThread(threads[i],&code); CloseHandle(threads[i]); if(code) return 7; }
    QueryPerformanceCounter(&end);
    printf("ENTRY count=%lu code_allocs=%ld protections=%ld flushes=%ld code_bytes=%ld create_us=%.3f\n",
        targets,allocations,protections,flushes,committed,
        1e6*(double)(end.QuadPart-start.QuadPart)/(double)frequency.QuadPart);
    saved_entry=procedures[0];
    if (targets == 1 && wow_window_entry_guest_target((WNDPROC)((BYTE *)saved_entry+16),&decoded)) return 14;
    for (i=0;i<targets;++i) {
        MEMORY_BASIC_INFORMATION info;
        target.procedure=WOW_WINDOW_PROC_TAG|i;
        SetLastError(0x12345678);
        if (wow_window_entry_for_guest(&target)!=procedures[i] || GetLastError()!=0x12345678 ||
            !wow_window_entry_guest_target(procedures[i],&decoded) || decoded.procedure!=target.procedure ||
            (DWORD)procedures[i](NULL,42,0,0)!=target.procedure) return 8;
        if (!VirtualQuery((void *)procedures[i],&info,sizeof(info)) || info.Protect!=PAGE_EXECUTE_READ) return 9;
        if (wow_window_entry_guest_target((WNDPROC)((BYTE *)procedures[i]+1),&decoded)) return 10;
    }
    for (round=0;round<9;++round) {
        QueryPerformanceCounter(&start);
        for (i=0;i<20000;++i) {
            ULONG which=(i*313u)%targets;
            target.procedure=WOW_WINDOW_PROC_TAG|which;
            if (wow_window_entry_for_guest(&target)!=procedures[which] ||
                !wow_window_entry_guest_target(procedures[which],&decoded) ||
                decoded.procedure!=target.procedure) return 11;
        }
        QueryPerformanceCounter(&end);
        printf("QUERY count=%lu round=%lu pairs=20000 us=%.3f\n",targets,round,
            1e6*(double)(end.QuadPart-start.QuadPart)/(double)frequency.QuadPart);
    }
    return 0;
}
