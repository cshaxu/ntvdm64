#include "compat/wow/wow_shared_clock_interface.h"
#include "compat/include/host_context.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/worker/mvdm_softpc_observation_interface.h"
#include "compat/include/mvdm_softpc_wow_page_domain.h"

enum { COMPAT_WOW_PAGE_BYTES = 4096, COMPAT_WOW_CLOCK_VA = 0x7ffe0000 };
static const ULONG compat_wow_paging_bit = 0x80000000u;
typedef struct compat_wow_window_record { struct compat_wow_window_record *next; ULONG window; } compat_wow_window_record;
static struct {
    compat_host_context *host;
    compat_wow_shared_clock clock;
    ULONG physical_clock, directory, guest_teb, dos_gdt, dos_cr3;
    USHORT limit;
    BOOL active, selected;
    SRWLOCK lock;
    compat_wow_window_record *buckets[256];
} compat_wow_domain;

static void compat_wow_observe(PCSTR stage) {
    const compat_guest_memory_cpu_access *cpu = compat_guest_memory_cpu_access_current();
    compat_worker_report_dpmi_mode_state(stage,cpu->cr0(),cpu->cr3(),0,0,0,0);
}
int compat_wow_softpc_wow_page_domain_active(void) {
    return compat_wow_domain.active && compat_host_context_current() == compat_wow_domain.host;
}
int mvdm_softpc_wow_page_domain_owns_gdt(ULONG base) {
    return compat_wow_domain.selected && compat_wow_domain.dos_gdt == base && compat_wow_softpc_wow_page_domain_active() &&
           compat_guest_memory_cpu_access_current()->gdt_base() == compat_wow_domain.guest_teb+COMPAT_WOW_PAGE_BYTES;
}
static void compat_wow_refresh_gdt(const compat_guest_memory_cpu_access *cpu) {
    ULONG teb = compat_wow_domain.guest_teb, gdt = teb+COMPAT_WOW_PAGE_BYTES;
    ULONG *table = (ULONG *)cpu->physical_pointer(gdt);
    memcpy(table,cpu->physical_pointer(compat_wow_domain.dos_gdt),1u+compat_wow_domain.limit);
    table[8] = 0xffff;
    table[9] = 0xcff200;
    table[14]=(teb<<16)|0xfff;
    table[15] = 0xf200 | HIBYTE(HIWORD(teb)) * 0x1000000u | LOBYTE(HIWORD(teb));
    cpu->set_gdt(gdt,compat_wow_domain.limit);
}
int mvdm_softpc_wow_page_domain_activate_wow_context(void) {
    if (!compat_wow_softpc_wow_page_domain_active()) return FALSE;
    compat_wow_refresh_gdt(compat_guest_memory_cpu_access_current());
    compat_wow_domain.selected = TRUE;
    compat_wow_observe("wow-domain-wow-gdt-active");
    return TRUE;
}
int mvdm_softpc_wow_page_domain_set_expected_windows_version(ULONG version) {
    if (!compat_wow_softpc_wow_page_domain_active()) return FALSE;
    compat_guest_memory_cpu_access_current()->store_dword(compat_wow_domain.guest_teb+0x50,version);
    return TRUE;
}
void mvdm_softpc_wow_page_domain_leave_protected(void) {
    if (compat_wow_softpc_wow_page_domain_active()) {
        const compat_guest_memory_cpu_access *cpu = compat_guest_memory_cpu_access_current();
        if (compat_wow_domain.selected) cpu->set_gdt(compat_wow_domain.dos_gdt,compat_wow_domain.limit);
        cpu->set_cr0(cpu->cr0() & ~compat_wow_paging_bit);
        cpu->set_cr3(compat_wow_domain.dos_cr3);
        compat_wow_domain.active = FALSE;
        compat_wow_observe("wow-domain-left");
    }
}
static BOOL compat_wow_eligible(const compat_guest_memory_cpu_access *cpu) {
    return cpu && (cpu->cr0() & 1) && !cpu->twenty_bit_wrapping();
}
int mvdm_softpc_wow_page_domain_reenter_protected(void) {
    if (!compat_wow_domain.host) return TRUE;
    const compat_guest_memory_cpu_access *cpu = compat_guest_memory_cpu_access_current();
    if (compat_wow_domain.host != compat_host_context_current() || !compat_host_context_active(compat_wow_domain.host) ||
        !compat_wow_eligible(cpu)) return FALSE;
    if (compat_wow_domain.active) return (cpu->cr0() & compat_wow_paging_bit) && cpu->cr3() == compat_wow_domain.directory;
    if (compat_wow_domain.dos_gdt != cpu->gdt_base() || cpu->paging()) return FALSE;
    cpu->set_cr3(compat_wow_domain.directory);
    cpu->set_cr0(cpu->cr0() | compat_wow_paging_bit);
    if (compat_wow_domain.selected) compat_wow_refresh_gdt(cpu);
    compat_wow_domain.active = TRUE;
    compat_wow_observe("wow-domain-reentered");
    return TRUE;
}
static void compat_wow_sweep(BOOL keep_live) {
    for (unsigned i = 0; i < ARRAYSIZE(compat_wow_domain.buckets); ++i) {
        compat_wow_window_record **link = compat_wow_domain.buckets+i;
        while (*link) {
            compat_wow_window_record *item = *link;
            if (keep_live && IsWindow((HWND)item->window)) link = &item->next;
            else { *link = item->next; free(item); }
        }
    }
}
static void compat_wow_teardown(void *unused) {
    (void)unused;
    mvdm_softpc_wow_page_domain_leave_protected();
    compat_wow_shared_clock_stop(&compat_wow_domain.clock);
    compat_wow_sweep(FALSE);
    const compat_guest_memory_cpu_access *cpu = compat_guest_memory_cpu_access_current();
    if (compat_wow_domain.physical_clock) cpu->remove_virtual_memory(compat_wow_domain.physical_clock);
    compat_wow_shared_clock_dispose(&compat_wow_domain.clock);
    if (compat_wow_domain.directory) cpu->free_virtual_memory(compat_wow_domain.directory);
    ZeroMemory(&compat_wow_domain,sizeof compat_wow_domain);
}
int mvdm_softpc_wow_page_domain_enter(void) {
    if (compat_wow_domain.host) return mvdm_softpc_wow_page_domain_reenter_protected();
    compat_host_context *host = compat_host_context_current();
    const compat_guest_memory_cpu_access *cpu = compat_guest_memory_cpu_access_current();
    if (!compat_host_context_active(host) || !compat_wow_eligible(cpu) || cpu->paging()) return FALSE;
    ULONG bytes = cpu->memory_size(), tables = 1 + ((bytes-1) >> 22);
    USHORT limit = cpu->gdt_limit();
    if (tables > (COMPAT_WOW_CLOCK_VA >> 22) || limit < 63 || bytes <= limit || cpu->gdt_base() >= bytes-limit) return FALSE;
    compat_wow_observe("wow-domain-create-begin");
    compat_wow_domain.host = host;
    compat_wow_domain.limit = limit;
    compat_wow_domain.dos_gdt = cpu->gdt_base();
    compat_wow_domain.dos_cr3 = cpu->cr3();
    ULONG total = (tables+3)*COMPAT_WOW_PAGE_BYTES + 1 + limit;
    if (!compat_wow_shared_clock_allocate(&compat_wow_domain.clock) ||
        cpu->allocate_virtual_memory(&compat_wow_domain.directory,total,TRUE) < 0 ||
        cpu->add_virtual_memory((ULONG)compat_wow_domain.clock.page,COMPAT_WOW_PAGE_BYTES,&compat_wow_domain.physical_clock) < 0 ||
        !compat_wow_shared_clock_start(&compat_wow_domain.clock) || !compat_worker_host_context_register(host,compat_wow_teardown,NULL)) {
        compat_wow_observe("wow-domain-create-failed");
        compat_wow_teardown(NULL);
        return FALSE;
    }
    ULONG *dir = (ULONG *)cpu->physical_pointer(compat_wow_domain.directory), *pages = dir+1024;
    ZeroMemory(dir,total);
    for (ULONG i = 0; i <= tables; ++i)
        dir[i == tables ? COMPAT_WOW_CLOCK_VA >> 22 : i] = (compat_wow_domain.directory + COMPAT_WOW_PAGE_BYTES*(i+1)) | 7;
    for (ULONG i = 0; i < bytes/COMPAT_WOW_PAGE_BYTES; ++i) pages[i] = (i << 12) | 7;
    pages[tables*1024 + (COMPAT_WOW_CLOCK_VA/COMPAT_WOW_PAGE_BYTES)%1024] = compat_wow_domain.physical_clock | 5;
    compat_wow_domain.guest_teb=compat_wow_domain.directory+(tables+2)*COMPAT_WOW_PAGE_BYTES;
    *(ULONG *)cpu->physical_pointer(compat_wow_domain.guest_teb+0x18) = compat_wow_domain.guest_teb;
    if (!mvdm_softpc_wow_page_domain_reenter_protected()) return FALSE;
    compat_wow_observe("wow-domain-entered");
    return TRUE;
}
static compat_wow_window_record **compat_wow_slot(USHORT id) {
    compat_wow_window_record **entry = &compat_wow_domain.buckets[LOBYTE(id) ^ HIBYTE(id)];
    for (; *entry && LOWORD((*entry)->window) != id; entry = &(*entry)->next) {}
    return entry;
}
static BOOL compat_wow_lock_windows(void) {
    if (compat_wow_domain.host && compat_wow_domain.host == compat_host_context_current()) {
        AcquireSRWLockExclusive(&compat_wow_domain.lock);
        return TRUE;
    }
    SetLastError(ERROR_INVALID_STATE);
    return FALSE;
}
int mvdm_softpc_wow_page_domain_refresh_window(ULONG full) {
    DWORD error = GetLastError();
    USHORT index = LOWORD(full);
    if (!index || !compat_wow_lock_windows()) return FALSE;
    BOOL ok = FALSE;
    if (IsWindow((HWND)full)) {
        if (GetDesktopWindow() == (HWND)full) compat_wow_sweep(TRUE);
        compat_wow_window_record **p=compat_wow_slot(index);
        if (!*p) *p = calloc(1,sizeof(compat_wow_window_record));
        ok = !!*p;
        if(ok)(*p)->window=full;
        else error = ERROR_OUTOFMEMORY;
    } else error = ERROR_INVALID_WINDOW_HANDLE;
    ReleaseSRWLockExclusive(&compat_wow_domain.lock);
    SetLastError(error);
    return ok;
}
ULONG mvdm_softpc_wow_page_domain_window_handle(USHORT index) {
    DWORD error = GetLastError();
    if (!compat_wow_lock_windows()) return 0;
    compat_wow_window_record **p=compat_wow_slot(index);
    compat_wow_window_record *w = *p;
    ULONG full = w ? w->window : 0;
    if(w&&!IsWindow((HWND)full)){
        *p=w->next;
        free(w);
        full=0;
    }
    ReleaseSRWLockExclusive(&compat_wow_domain.lock);
    SetLastError(error);
    return full;
}
int mvdm_softpc_wow_page_domain_client_desktop_ready(void) {
    return compat_wow_softpc_wow_page_domain_active() && compat_wow_domain.selected &&
        mvdm_softpc_wow_page_domain_refresh_window((ULONG)GetDesktopWindow());
}
