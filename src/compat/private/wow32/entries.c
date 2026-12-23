#include "wow_window_procedure_entry.h"
#include "wow_task_entry.h"
#include "wow_user_borrow_scope.h"
#include "wow_user_object_bindings.h"
BOOL WINAPI wow_dialog_init(HWND);
BOOL wow_edit_notify(WPARAM,LPARAM);
#if !defined(_M_IX86)
#error WOW callbacks require 32-bit x86 stdcall
#endif

typedef wow_window_dispatch_target Entry;
typedef struct Route {
    struct Route *chain;
    WNDPROC address;
    wow_window_dispatch_target target;
} Route;
enum { stride = 16, per_page = 4096/stride };
typedef struct Page {
    struct Page *older;
    BYTE *base;
    unsigned count;
    Route routes[per_page];
} Page;
static Page *pages;
static Route *cache[509];
static SRWLOCK factory = SRWLOCK_INIT;

static LRESULT WINAPI enter_guest(Entry *t,HWND w,UINT m,WPARAM p,LPARAM l) {
    wow_user_runtime_thread *owner = wow_user_runtime_current();
    BOOL acquire = owner && !owner->exclusive_held;
    if (acquire && !wow_user_enter_task(owner)) wow_user_native_call_failed("callback",GetLastError());
    wow_window_borrow view = {0};
    __try {
        switch (m) {
        case WM_NCCREATE: wow_user_window_public_guest_handle(w); break;
        case WM_INITDIALOG: if (!wow_dialog_init(w)) return 0; break;
        case WM_COMMAND: if (wow_edit_notify(p,l)) return 0; break;
        }
        PVOID words = wow_window_words(w,&view);
        LRESULT result;
        result = t->callback(w, m, p, l, t->procedure, words);
        return result;
    } __finally {
        if (view.window) wow_window_words_release(&view);
        if (acquire && !wow_user_runtime_leave(owner)) wow_user_native_call_failed("callback leave",GetLastError());
    }
}
static BOOL grow(void) {
    HANDLE heap = GetProcessHeap();
    Page *block = HeapAlloc(heap,HEAP_ZERO_MEMORY,sizeof *block);
    if (!block) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE; }
    DWORD protect;
    block->base = VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if (block->base) {
        for (unsigned i = 0; i < per_page; ++i) {
            /* Preserve the return address and insert the descriptor before HWND. */
            BYTE code[stride] = {0x58,0x68,0,0,0,0,0x50,0xe9,0,0,0,0,0xcc,0xcc,0xcc,0xcc};
            Route *r = block->routes+i;
            PBYTE pc = block->base+i*stride;
            DWORD descriptor = (DWORD)&r->target, delta = (DWORD)enter_guest-(DWORD)(pc+12);
            memcpy(code+2,&descriptor,4);
            memcpy(code+8,&delta,4);
            memcpy(pc,code,stride);
            r->address = (WNDPROC)pc;
        }
        if (VirtualProtect(block->base,4096,PAGE_EXECUTE_READ,&protect) &&
            FlushInstructionCache(GetCurrentProcess(),block->base,4096)) {
            block->older = pages;
            pages = block;
            return TRUE;
        }
    }
    DWORD error = GetLastError();
    if (block->base) VirtualFree(block->base,0,MEM_RELEASE);
    HeapFree(heap,0,block);
    SetLastError(error);
    return FALSE;
}
WNDPROC WINAPI wow_window_entry_for_guest(const wow_window_dispatch_target *target) {
    if (!target || !target->wow_encoded || !target->procedure || !target->callback) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    DWORD error = GetLastError();
    Route **head = cache+target->procedure%ARRAYSIZE(cache);
    AcquireSRWLockExclusive(&factory);
    Route *r = *head;
    for (; r; r = r->chain)
        if (target->callback == r->target.callback && target->procedure == r->target.procedure) break;
    if (!r && ((pages && pages->count < per_page) || grow())) {
        r = pages->routes+pages->count++;
        r->target = *target;
        r->chain = *head;
        *head = r;
    }
    if (!r) error = GetLastError();
    ReleaseSRWLockExclusive(&factory);
    SetLastError(error);
    return r ? r->address : NULL;
}
BOOL WINAPI wow_window_entry_guest_target(WNDPROC address,wow_window_dispatch_target *out) {
    if (!out) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    AcquireSRWLockShared(&factory);
    BOOL found = FALSE;
    for (Page *block = pages; block; block = block->older) {
        DWORD distance = (DWORD)address-(DWORD)block->base;
        if (distance % stride || distance/stride >= block->count) continue;
        *out = block->routes[distance/stride].target;
        found = TRUE;
        break;
    }
    ReleaseSRWLockShared(&factory);
    return found;
}
