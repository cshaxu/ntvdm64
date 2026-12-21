#include "wow_window_procedure_entry.h"

#include "wow_task_entry.h"
#include "wow_user_object_bindings.h"
PVOID WINAPI wow_window_words(HWND);
BOOL WINAPI wow_dialog_init(HWND);
BOOL wow_edit_notify(WPARAM,LPARAM);
VOID WINAPI wow_window_words_release(PVOID);

static SRWLOCK lock = SRWLOCK_INIT;

#if !defined(_M_IX86)
#error WOW procedure entries require the x86 ABI
#endif
/* Preserve all previously returned identities for the worker lifetime. */
typedef struct Entry {
    wow_window_dispatch_target target;
    struct Entry *next;
    BYTE *code;
} Entry;
typedef struct Page {
    struct Page *next;
    BYTE *code;
    Entry *entries;
    ULONG used,slots;
} Page;
static Page *pages;
static Entry *buckets[257];
static LRESULT WINAPI enter_guest(Entry *entry,HWND w,UINT m,WPARAM p,LPARAM l)
{
    const wow_window_dispatch_target *t=&entry->target;
    wow_user_runtime_thread *thread=wow_user_runtime_current();
    BOOL entered=thread&&!thread->exclusive_held;
    if(entered&&!wow_user_enter_task(thread))wow_user_native_call_failed("callback",GetLastError());
    /* Native child creation can bypass the WOW CreateWindow entry. */
    if(m==WM_NCCREATE)wow_user_window_public_guest_handle(w);
    void *words=NULL;
    LRESULT result=0;
    __try {
        if(m==WM_INITDIALOG&&!wow_dialog_init(w))__leave;
        if(m==WM_COMMAND&&wow_edit_notify(p,l))__leave;
        words=wow_window_words(w);
        result = t->callback(w, m, p, l, t->procedure, words);
    } __finally {
        if (words) wow_window_words_release(words);
        if(entered&&!wow_user_runtime_leave(thread))wow_user_native_call_failed("callback leave",GetLastError());
    }
    return result;
}

#define ENTRY_STRIDE 16u
static BOOL grow(void)
{
    DWORD old_protection,error;
    ULONG i,immediate,relative;
    SYSTEM_INFO system;
    GetSystemInfo(&system);
    ULONG slots=system.dwPageSize/ENTRY_STRIDE;
    HANDLE heap=GetProcessHeap();
    Page *page=HeapAlloc(heap,HEAP_ZERO_MEMORY,sizeof(*page));
    if(!page){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
    page->entries=HeapAlloc(heap,0,slots*sizeof(Entry));
    if(!page->entries){SetLastError(ERROR_NOT_ENOUGH_MEMORY);goto failed;}
    page->slots=slots;
    page->code=VirtualAlloc(NULL,system.dwPageSize,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if (!page->code) goto failed;
    /* stdcall caller: [return, HWND, message, WPARAM, LPARAM]. Insert the
     * immutable descriptor after the return address, then tail-jump to the
     * five-argument stdcall entrance. Its ret20 removes our added argument
     * as well as the caller's original four. The original return address
     * remains unchanged, including on hosts with shadow-stack checking.
     * EAX is volatile in the selected x86 callback ABI. */
    FillMemory(page->code,system.dwPageSize,0xcc);
    for (i=0; i<slots; ++i) {
        Entry *entry=&page->entries[i];
        entry->code=page->code+i*ENTRY_STRIDE;
        entry->code[0]=0x58; /* pop eax */
        entry->code[1]=0x68; /* push descriptor */
        immediate=(ULONG)(ULONG_PTR)entry;
        CopyMemory(entry->code+2,&immediate,sizeof(immediate));
        entry->code[6]=0x50; /* push eax */
        entry->code[7]=0xe9; /* jmp enter_guest */
        relative=(ULONG)(ULONG_PTR)enter_guest-(ULONG)(ULONG_PTR)(entry->code+12);
        CopyMemory(entry->code+8,&relative,sizeof(relative));
    }
    if (!VirtualProtect(page->code,system.dwPageSize,PAGE_EXECUTE_READ,&old_protection) ||
        !FlushInstructionCache(GetCurrentProcess(),page->code,system.dwPageSize)) goto failed;
    page->next=pages;pages=page;
    return TRUE;
failed:
    error=GetLastError();
    if(page->code)VirtualFree(page->code,0,MEM_RELEASE);
    if(page->entries)HeapFree(heap,0,page->entries);
    HeapFree(heap,0,page);
    SetLastError(error);
    return FALSE;
}
WNDPROC WINAPI wow_window_entry_for_guest(const wow_window_dispatch_target *t)
{
    if(!t || !t->callback || !t->procedure || !t->wow_encoded){SetLastError(ERROR_INVALID_PARAMETER);return NULL;}
    DWORD saved=GetLastError();
    Entry **bucket=&buckets[t->procedure%ARRAYSIZE(buckets)];
    AcquireSRWLockExclusive(&lock);
    Entry *e=*bucket;
    while(e && (e->target.procedure!=t->procedure || e->target.callback!=t->callback))e=e->next;
    if(!e){
        if((!pages || pages->used==pages->slots) && !grow())saved=GetLastError();
        else{
            e=&pages->entries[pages->used++];
            e->target=*t;e->next=*bucket;*bucket=e;
        }
    }
    ReleaseSRWLockExclusive(&lock);
    SetLastError(saved);
    return e?(WNDPROC)e->code:NULL;
}
BOOL WINAPI wow_window_entry_guest_target(WNDPROC proc,wow_window_dispatch_target *t)
{
    if(!t){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    AcquireSRWLockShared(&lock);
    Page *page=pages;
    for(;page;page=page->next){
        ULONG offset=(ULONG_PTR)proc-(ULONG_PTR)page->code;
        if(offset<page->used*ENTRY_STRIDE && !(offset%ENTRY_STRIDE)){
            *t=page->entries[offset/ENTRY_STRIDE].target;
            break;
        }
    }
    ReleaseSRWLockShared(&lock);
    return page!=NULL;
}
