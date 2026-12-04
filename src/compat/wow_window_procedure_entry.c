#include <windows.h>
#include <winternl.h>
#include "wow_window_procedure_entry.h"
#include "wow_window_words_binding.h"

#if !defined(_M_IX86)
#error The recovered WOW native procedure entry uses the Win32 x86 ABI.
#endif

/* ADAPTER-WOW-072. Original USER can dispatch a WNDPROC_WOW word directly
 * through pfnWowWndProcEx. Modern native USER cannot call that guest word.
 * Supply only the missing native ABI entry; original DispatchClientMessage,
 * W32Win16WndProcEx and CallBack16 continue to perform actual WOW work.
 *
 * This cache is not another window-procedure registry. A descriptor never
 * changes target and is not keyed by HWND/class. Native USER owns the WND
 * slot; original CLS owns WOW class behavior. An old entry must still call
 * its saved original target rather than either owner's current selection.
 * Original wsubcls.c likewise retains saved thunk identities for the worker
 * lifetime. The existing provider load lifetime must cover native callbacks.
 */
typedef struct wow_window_procedure_entry {
    wow_window_dispatch_target target;
    BYTE *code;
} wow_window_procedure_entry;

static SRWLOCK entry_lock = SRWLOCK_INIT;
/* Every slot is emitted before its page becomes RX. Descriptor targets are
 * filled only before publication; no published code or target is rewritten. */
#define ENTRY_STRIDE 16u
typedef struct entry_page {
    struct entry_page *next;
    BYTE *code;
    ULONG used, slots;
    wow_window_procedure_entry entries[1];
} entry_page;
static entry_page *pages;
static wow_window_procedure_entry **index;
static ULONG entry_count, entry_capacity;

static LRESULT WINAPI enter_guest(wow_window_procedure_entry *entry,
    HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    LONG result = message == WM_CREATE ? -1 : 0;
    (void)wow_window_dispatch_immutable(window,message,wp,lp,&entry->target,&result);
    return result;
}

static ULONG target_position(const wow_window_dispatch_target *target)
{
    ULONG low=0, high=entry_count;
    while (low < high) {
        ULONG mid=low+(high-low)/2;
        const wow_window_dispatch_target *value=&index[mid]->target;
        if (value->procedure < target->procedure ||
            (value->procedure == target->procedure &&
             (ULONG_PTR)value->callback < (ULONG_PTR)target->callback)) low=mid+1;
        else high=mid;
    }
    return low;
}

static ULONG code_position(WNDPROC procedure)
{
    ULONG low=0, high=entry_count;
    while (low < high) {
        ULONG mid=low+(high-low)/2;
        if ((ULONG_PTR)index[entry_capacity+mid]->code < (ULONG_PTR)procedure) low=mid+1;
        else high=mid;
    }
    return low;
}

/* Called under the entry lock, without dispatching guest/native procedures.
 * All fallible work completes before the new page/index are made visible. */
static BOOL grow_entries(void)
{
    entry_page *page;
    wow_window_procedure_entry **replacement=NULL;
    ULONG slots, capacity, i, immediate, relative;
    DWORD error, old_protection;
    SYSTEM_INFO system;
    GetSystemInfo(&system);
    slots=system.dwPageSize/ENTRY_STRIDE;
    if (!slots || slots > (MAXDWORD-sizeof(*page))/sizeof(page->entries[0]) ||
        entry_capacity > MAXDWORD/(2*sizeof(*index))-slots) {
        SetLastError(ERROR_ARITHMETIC_OVERFLOW); return FALSE;
    }
    capacity=entry_capacity+slots;
    page=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,
        sizeof(*page)+(slots-1)*sizeof(page->entries[0]));
    if (!page) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE; }
    replacement=HeapAlloc(GetProcessHeap(),0,2*capacity*sizeof(*index));
    if (!replacement) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); goto failed; }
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
        wow_window_procedure_entry *entry=&page->entries[i];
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
    if (index) {
        CopyMemory(replacement,index,entry_count*sizeof(*index));
        CopyMemory(replacement+capacity,index+entry_capacity,entry_count*sizeof(*index));
        HeapFree(GetProcessHeap(),0,index);
    }
    index=replacement; entry_capacity=capacity;
    page->next=pages; pages=page;
    return TRUE;
failed:
    error=GetLastError();
    if (page->code) VirtualFree(page->code,0,MEM_RELEASE);
    if (replacement) HeapFree(GetProcessHeap(),0,replacement);
    HeapFree(GetProcessHeap(),0,page);
    SetLastError(error);
    return FALSE;
}

WNDPROC WINAPI wow_window_entry_for_guest(const wow_window_dispatch_target *target)
{
    wow_window_procedure_entry *entry;
    ULONG position, code;
    DWORD saved=GetLastError(), error;
    if (!target || !target->wow_encoded ||
            !WOW_WINDOW_IS_GUEST_PROC(target->procedure) || !target->callback) {
        SetLastError(ERROR_INVALID_PARAMETER); return NULL;
    }
    AcquireSRWLockShared(&entry_lock);
    position=target_position(target);
    entry=position < entry_count ? index[position] : NULL;
    if (entry && (entry->target.procedure != target->procedure ||
        entry->target.callback != target->callback)) entry=NULL;
    ReleaseSRWLockShared(&entry_lock);
    if (entry) { SetLastError(saved); return (WNDPROC)entry->code; }
    AcquireSRWLockExclusive(&entry_lock);
    position=target_position(target);
    if (position < entry_count && index[position]->target.procedure == target->procedure &&
            index[position]->target.callback == target->callback) entry=index[position];
    else {
        if ((!pages || pages->used == pages->slots) && !grow_entries()) {
            error=GetLastError(); ReleaseSRWLockExclusive(&entry_lock);
            SetLastError(error); return NULL;
        }
        entry=&pages->entries[pages->used++];
        entry->target=*target;
        code=code_position((WNDPROC)entry->code);
        MoveMemory(index+position+1,index+position,(entry_count-position)*sizeof(*index));
        MoveMemory(index+entry_capacity+code+1,index+entry_capacity+code,
            (entry_count-code)*sizeof(*index));
        index[position]=index[entry_capacity+code]=entry;
        ++entry_count;
    }
    ReleaseSRWLockExclusive(&entry_lock);
    SetLastError(saved);
    return (WNDPROC)entry->code;
}

BOOL WINAPI wow_window_entry_guest_target(WNDPROC procedure,
    wow_window_dispatch_target *target)
{
    ULONG position;
    DWORD saved=GetLastError();
    BOOL found=FALSE;
    if (!target) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    AcquireSRWLockShared(&entry_lock);
    position=code_position(procedure);
    if (position < entry_count && (WNDPROC)index[entry_capacity+position]->code == procedure) {
        *target=index[entry_capacity+position]->target;
        found=TRUE;
    }
    ReleaseSRWLockShared(&entry_lock);
    SetLastError(saved);
    return found;
}
