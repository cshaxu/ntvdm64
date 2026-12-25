#include "../include/wow_window_procedure_entry.h"
#include "wow_task_entry_interface.h"
#include "wow_user_borrow_scope_interface.h"
#include "../xp-abi/wow_user_object_bindings.h"
BOOL WINAPI compat_wow_dialog_init(HWND);
BOOL compat_wow_edit_notify(WPARAM,LPARAM);
#if !defined(_M_IX86)
#error WOW callbacks require 32-bit x86 stdcall
#endif

typedef wow_window_dispatch_target compat_wow_entry;
typedef struct compat_wow_route {
    struct compat_wow_route *chain;
    WNDPROC address;
    wow_window_dispatch_target target;
} compat_wow_route;
enum { COMPAT_WOW_STRIDE = 16, COMPAT_WOW_PER_PAGE = 4096/COMPAT_WOW_STRIDE };
typedef struct compat_wow_page {
    struct compat_wow_page *older;
    BYTE *base;
    unsigned count;
    compat_wow_route routes[COMPAT_WOW_PER_PAGE];
} compat_wow_page;
static compat_wow_page *compat_wow_pages;
static compat_wow_route *compat_wow_cache[509];
static SRWLOCK compat_wow_factory = SRWLOCK_INIT;

static LRESULT WINAPI compat_wow_enter_guest(compat_wow_entry *t,HWND w,UINT m,WPARAM p,LPARAM l) {
    compat_wow_user_runtime_thread *owner = wow_user_runtime_current();
    BOOL acquire = owner && !owner->exclusive_held;
    if (acquire && !compat_wow_user_enter_task(owner)) compat_wow_user_native_call_failed("callback",GetLastError());
    compat_wow_window_borrow view = {0};
    __try {
        switch (m) {
        case WM_NCCREATE: wow_user_window_public_guest_handle(w); break;
        case WM_INITDIALOG: if (!compat_wow_dialog_init(w)) return 0; break;
        case WM_COMMAND: if (compat_wow_edit_notify(p,l)) return 0; break;
        }
        PVOID words = compat_wow_window_words(w,&view);
        LRESULT result;
        result = t->callback(w, m, p, l, t->procedure, words);
        return result;
    } __finally {
        if (view.window) compat_wow_window_words_release(&view);
        if (acquire && !wow_user_runtime_leave(owner)) compat_wow_user_native_call_failed("callback leave",GetLastError());
    }
}
static BOOL compat_wow_grow(void) {
    HANDLE heap = GetProcessHeap();
    compat_wow_page *block = HeapAlloc(heap,HEAP_ZERO_MEMORY,sizeof *block);
    if (!block) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE; }
    DWORD protect;
    block->base = VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if (block->base) {
        for (unsigned i = 0; i < COMPAT_WOW_PER_PAGE; ++i) {
            /* Preserve the return address and insert the descriptor before HWND. */
            BYTE code[COMPAT_WOW_STRIDE] = {0x58,0x68,0,0,0,0,0x50,0xe9,0,0,0,0,0xcc,0xcc,0xcc,0xcc};
            compat_wow_route *r = block->routes+i;
            PBYTE pc = block->base+i*COMPAT_WOW_STRIDE;
            DWORD descriptor = (DWORD)&r->target, delta = (DWORD)compat_wow_enter_guest-(DWORD)(pc+12);
            memcpy(code+2,&descriptor,4);
            memcpy(code+8,&delta,4);
            memcpy(pc,code,COMPAT_WOW_STRIDE);
            r->address = (WNDPROC)pc;
        }
        if (VirtualProtect(block->base,4096,PAGE_EXECUTE_READ,&protect) &&
            FlushInstructionCache(GetCurrentProcess(),block->base,4096)) {
            block->older = compat_wow_pages;
            compat_wow_pages = block;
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
    compat_wow_route **head = compat_wow_cache+target->procedure%ARRAYSIZE(compat_wow_cache);
    AcquireSRWLockExclusive(&compat_wow_factory);
    compat_wow_route *r = *head;
    for (; r; r = r->chain)
        if (target->callback == r->target.callback && target->procedure == r->target.procedure) break;
    if (!r && ((compat_wow_pages && compat_wow_pages->count < COMPAT_WOW_PER_PAGE) || compat_wow_grow())) {
        r = compat_wow_pages->routes+compat_wow_pages->count++;
        r->target = *target;
        r->chain = *head;
        *head = r;
    }
    if (!r) error = GetLastError();
    ReleaseSRWLockExclusive(&compat_wow_factory);
    SetLastError(error);
    return r ? r->address : NULL;
}
BOOL WINAPI compat_wow_window_entry_guest_target(WNDPROC address,wow_window_dispatch_target *out) {
    if (!out) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    AcquireSRWLockShared(&compat_wow_factory);
    BOOL found = FALSE;
    for (compat_wow_page *block = compat_wow_pages; block; block = block->older) {
        DWORD distance = (DWORD)address-(DWORD)block->base;
        if (distance % COMPAT_WOW_STRIDE || distance/COMPAT_WOW_STRIDE >= block->count) continue;
        *out = block->routes[distance/COMPAT_WOW_STRIDE].target;
        found = TRUE;
        break;
    }
    ReleaseSRWLockShared(&compat_wow_factory);
    return found;
}
