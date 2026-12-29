/* Execute the actual x86 entries, with an identity-only dispatch seam.
 * The production lifecycle fixture separately checks real window ownership. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wow_window_procedure_entry.h"
#define WOW_WINDOW_PROC_TAG 0xc0000000u
static volatile LONG compat_wow_test_operations, compat_wow_test_allocations, compat_wow_test_protections, compat_wow_test_flushes, compat_wow_test_committed;
static LONG compat_wow_test_fail_at;
static BOOL compat_wow_test_inject(void)
{
    if (InterlockedIncrement(&compat_wow_test_operations) != compat_wow_test_fail_at) return FALSE;
    SetLastError(ERROR_NOT_ENOUGH_MEMORY); return TRUE;
}
static void *WINAPI compat_wow_test_allocate(HANDLE h, DWORD f, SIZE_T n)
{ return compat_wow_test_inject() ? NULL : HeapAlloc(h,f,n); }
static void *WINAPI compat_wow_test_allocate_code(void *p, SIZE_T n, DWORD a, DWORD f)
{
    void *value;
    if (compat_wow_test_inject()) return NULL;
    value=VirtualAlloc(p,n,a,f);
    if (value) { InterlockedIncrement(&compat_wow_test_allocations); InterlockedExchangeAdd(&compat_wow_test_committed,(LONG)n); }
    return value;
}
static BOOL WINAPI compat_wow_test_fixture_protect(void *p, SIZE_T n, DWORD f, DWORD *old)
{
    InterlockedIncrement(&compat_wow_test_protections);
    if (f != PAGE_EXECUTE_READ || compat_wow_test_inject()) return FALSE;
    return VirtualProtect(p,n,f,old);
}
static BOOL WINAPI compat_wow_test_flush(HANDLE h, const void *p, SIZE_T n)
{ InterlockedIncrement(&compat_wow_test_flushes); return !compat_wow_test_inject() && FlushInstructionCache(h,p,n); }
static BOOL WINAPI compat_wow_test_release_code(void *p, SIZE_T n, DWORD f)
{
    MEMORY_BASIC_INFORMATION info;
    BOOL result;
    VirtualQuery(p,&info,sizeof(info));
    result=VirtualFree(p,n,f);
    if (result) InterlockedExchangeAdd(&compat_wow_test_committed,-(LONG)info.RegionSize);
    return result;
}
#define HeapAlloc compat_wow_test_allocate
#define VirtualAlloc compat_wow_test_allocate_code
#define VirtualProtect compat_wow_test_fixture_protect
#define VirtualFree compat_wow_test_release_code
#define FlushInstructionCache compat_wow_test_flush
#ifndef WOW_ENTRY_OWNER_SOURCE
#define WOW_ENTRY_OWNER_SOURCE "compat/wow/entries.c"
#endif
#include WOW_ENTRY_OWNER_SOURCE
#undef HeapAlloc
#undef VirtualAlloc
#undef VirtualProtect
#undef VirtualFree
#undef FlushInstructionCache
static WNDPROC compat_wow_test_saved_entry;
static DWORD WINAPI compat_wow_test_callback(HWND w, UINT m, UINT p, LONG l, DWORD target, PVOID v)
{
    (void)v;
    if (m == 42 && (DWORD)compat_wow_test_saved_entry(w,0,p,l) != WOW_WINDOW_PROC_TAG) ExitProcess(12);
    return target;
}
compat_wow_user_runtime_thread *WINAPI wow_user_runtime_current(void){return NULL;}
BOOL WINAPI compat_wow_user_enter_task(compat_wow_user_runtime_thread *t){(void)t;return FALSE;}
BOOL WINAPI wow_user_runtime_leave(compat_wow_user_runtime_thread *t){(void)t;return FALSE;}
__declspec(noreturn) void WINAPI compat_wow_user_native_call_failed(const char *s,DWORD e){(void)s;(void)e;ExitProcess(16);}
PVOID WINAPI compat_wow_window_words(HWND w,compat_wow_window_borrow *b){(void)w;(void)b;return NULL;}
VOID WINAPI compat_wow_window_words_release(compat_wow_window_borrow *p){(void)p;}
BOOL WINAPI compat_wow_dialog_init(HWND w){(void)w;return TRUE;}
BOOL compat_wow_edit_notify(WPARAM w,LPARAM l){(void)w;(void)l;return FALSE;}
HWND WINAPI wow_user_window_public_guest_handle(HWND w){return w;}
static WNDPROC compat_wow_test_procedures[1024];
static ULONG compat_wow_test_targets;
static DWORD WINAPI compat_wow_test_concurrent(void *unused)
{
    ULONG i;
    (void)unused;
    for (i=0;i<compat_wow_test_targets;++i) {
        wow_window_dispatch_target target={WOW_WINDOW_PROC_TAG|i,compat_wow_test_callback,TRUE};
        WNDPROC p=wow_window_entry_for_guest(&target);
        if (!p) return 1;
        /* Publication through the shared factory must always deduplicate. */
        if (InterlockedCompareExchangePointer((PVOID volatile *)&compat_wow_test_procedures[i],(PVOID)p,NULL) != NULL &&
            compat_wow_test_procedures[i] != p) return 2;
    }
    return 0;
}
static int compat_wow_test_vector(ULONG count, int step, BOOL next)
{
    ULONG i, round;
    HANDLE threads[8];
    LARGE_INTEGER frequency, start, end;
    wow_window_dispatch_target target={WOW_WINDOW_PROC_TAG,compat_wow_test_callback,TRUE}, decoded;
    if (step) {
        if (next) {
            for (i=0;i<256;++i) {
                target.procedure=WOW_WINDOW_PROC_TAG|i;
                if (!wow_window_entry_for_guest(&target)) return 13;
            }
            target.procedure=WOW_WINDOW_PROC_TAG|256;
        }
        LONG before=compat_wow_test_committed;
        compat_wow_page *prior=compat_wow_pages;
        compat_wow_test_fail_at=compat_wow_test_operations+step;
        if (wow_window_entry_for_guest(&target) || GetLastError()!=ERROR_NOT_ENOUGH_MEMORY) return 3;
        if (compat_wow_test_operations!=compat_wow_test_fail_at || compat_wow_test_committed!=before || compat_wow_pages!=prior) return 17;
        compat_wow_test_fail_at=0;
    }
    compat_wow_test_targets=count;
    if (!compat_wow_test_targets || compat_wow_test_targets>1024) return 4;
    QueryPerformanceFrequency(&frequency); QueryPerformanceCounter(&start);
    /* Concurrent creation exercises the miss/deduplication path too. */
    for (i=0;i<8;++i) { threads[i]=CreateThread(NULL,0,compat_wow_test_concurrent,NULL,0,NULL); if(!threads[i]) return 5; }
    if (WaitForMultipleObjects(8,threads,TRUE,30000)!=WAIT_OBJECT_0) return 6;
    for (i=0;i<8;++i) { DWORD code; GetExitCodeThread(threads[i],&code); CloseHandle(threads[i]); if(code) return 7; }
    QueryPerformanceCounter(&end);
    printf("ENTRY count=%lu code_allocs=%ld protections=%ld flushes=%ld code_bytes=%ld create_us=%.3f\n",
        compat_wow_test_targets,compat_wow_test_allocations,compat_wow_test_protections,compat_wow_test_flushes,compat_wow_test_committed,
        1e6*(double)(end.QuadPart-start.QuadPart)/(double)frequency.QuadPart);
    compat_wow_test_saved_entry=compat_wow_test_procedures[0];
    if (compat_wow_test_targets == 1 && compat_wow_window_entry_guest_target((WNDPROC)((BYTE *)compat_wow_test_saved_entry+16),&decoded)) return 14;
    for (i=0;i<compat_wow_test_targets;++i) {
        MEMORY_BASIC_INFORMATION info;
        target.procedure=WOW_WINDOW_PROC_TAG|i;
        SetLastError(0x12345678);
        if (wow_window_entry_for_guest(&target)!=compat_wow_test_procedures[i] || GetLastError()!=0x12345678 ||
            !compat_wow_window_entry_guest_target(compat_wow_test_procedures[i],&decoded) || decoded.procedure!=target.procedure ||
            (DWORD)compat_wow_test_procedures[i](NULL,42,0,0)!=target.procedure) return 8;
        if (!VirtualQuery((void *)compat_wow_test_procedures[i],&info,sizeof(info)) || info.Protect!=PAGE_EXECUTE_READ) return 9;
        if (compat_wow_window_entry_guest_target((WNDPROC)((BYTE *)compat_wow_test_procedures[i]+1),&decoded)) return 10;
    }
    for (round=0;round<9;++round) {
        QueryPerformanceCounter(&start);
        for (i=0;i<20000;++i) {
            ULONG which=(i*313u)%compat_wow_test_targets;
            target.procedure=WOW_WINDOW_PROC_TAG|which;
            if (wow_window_entry_for_guest(&target)!=compat_wow_test_procedures[which] ||
                !compat_wow_window_entry_guest_target(compat_wow_test_procedures[which],&decoded) ||
                decoded.procedure!=target.procedure) return 11;
        }
        QueryPerformanceCounter(&end);
        printf("QUERY count=%lu round=%lu pairs=20000 us=%.3f\n",compat_wow_test_targets,round,
            1e6*(double)(end.QuadPart-start.QuadPart)/(double)frequency.QuadPart);
    }
    return 0;
}
int __cdecl main(int argc, char **argv)
{
    LARGE_INTEGER frequency, start, end;
    ULONG count=argc>1 ? (ULONG)atoi(argv[1]) : 1024;
    if (argc<4 || strcmp(argv[2],"--batch"))
        return compat_wow_test_vector(count,argc>=3 ? atoi(argv[2]) : 0,argc==4);
    QueryPerformanceFrequency(&frequency);
    for (int i=3;i<argc;++i) {
        BOOL next=!strncmp(argv[i],"next-",5);
        if (!next && strncmp(argv[i],"first-",6)) return 4;
        const char *step=argv[i]+(next ? 5 : 6);
        if (*step<'1' || *step>'4' || step[1]) return 4;
        QueryPerformanceCounter(&start);
        int result=compat_wow_test_vector(count,*step-'0',next);
        if (result) return result;
        /* All eight callers have joined. Drop every reference before freeing their pages. */
        compat_wow_test_saved_entry=NULL;
        ZeroMemory(compat_wow_test_procedures,sizeof(compat_wow_test_procedures));
        ZeroMemory(compat_wow_cache,sizeof(compat_wow_cache));
        while (compat_wow_pages) {
            compat_wow_page *page=compat_wow_pages;
            compat_wow_pages=page->older;
            if (!compat_wow_test_release_code(page->base,0,MEM_RELEASE) ||
                !HeapFree(GetProcessHeap(),0,page)) return 18;
        }
        if (compat_wow_test_committed) return 19;
        compat_wow_test_operations=compat_wow_test_allocations=0;
        compat_wow_test_protections=compat_wow_test_flushes=0;
        QueryPerformanceCounter(&end);
        printf("VECTOR %s us=%.0f\n",argv[i],1e6*(double)(end.QuadPart-start.QuadPart)/(double)frequency.QuadPart);
    }
    return 0;
}
