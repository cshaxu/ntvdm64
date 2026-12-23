#include "compat/include/wow_shared_clock.h"
#include "compat/include/host_context.h"
#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/mvdm_softpc_observation.h"
#include "compat/include/mvdm_softpc_wow_page_domain.h"

enum { PAGE_BYTES = 4096, clock_va = 0x7ffe0000 };
static const ULONG paging_bit = 0x80000000u;
typedef struct window_record { struct window_record *next; ULONG window; } window_record;
static struct {
    compat_host_context *host;
    compat_wow_shared_clock clock;
    ULONG physical_clock, directory, guest_teb, dos_gdt, dos_cr3;
    USHORT limit;
    BOOL active, selected;
    SRWLOCK lock;
    window_record *buckets[256];
} domain;

static void observe(PCSTR stage) {
    const mvdm_cpu_access *cpu = mvdm_cpu_access_current();
    mvdm_softpc_report_dpmi_mode_state(stage,cpu->cr0(),cpu->cr3(),0,0,0,0);
}
int mvdm_softpc_wow_page_domain_active(void) {
    return domain.active && compat_host_context_current() == domain.host;
}
int mvdm_softpc_wow_page_domain_owns_gdt(ULONG base) {
    return domain.selected && domain.dos_gdt == base && mvdm_softpc_wow_page_domain_active() &&
           mvdm_cpu_access_current()->gdt_base() == domain.guest_teb+PAGE_BYTES;
}
static void refresh_gdt(const mvdm_cpu_access *cpu) {
    ULONG teb = domain.guest_teb, gdt = teb+PAGE_BYTES;
    ULONG *table = (ULONG *)cpu->physical_pointer(gdt);
    memcpy(table,cpu->physical_pointer(domain.dos_gdt),1u+domain.limit);
    table[8] = 0xffff;
    table[9] = 0xcff200;
    table[14]=(teb<<16)|0xfff;
    table[15] = 0xf200 | HIBYTE(HIWORD(teb)) * 0x1000000u | LOBYTE(HIWORD(teb));
    cpu->set_gdt(gdt,domain.limit);
}
int mvdm_softpc_wow_page_domain_activate_wow_context(void) {
    if (!mvdm_softpc_wow_page_domain_active()) return FALSE;
    refresh_gdt(mvdm_cpu_access_current());
    domain.selected = TRUE;
    observe("wow-domain-wow-gdt-active");
    return TRUE;
}
int mvdm_softpc_wow_page_domain_set_expected_windows_version(ULONG version) {
    if (!mvdm_softpc_wow_page_domain_active()) return FALSE;
    mvdm_cpu_access_current()->store_dword(domain.guest_teb+0x50,version);
    return TRUE;
}
void mvdm_softpc_wow_page_domain_leave_protected(void) {
    if (mvdm_softpc_wow_page_domain_active()) {
        const mvdm_cpu_access *cpu = mvdm_cpu_access_current();
        if (domain.selected) cpu->set_gdt(domain.dos_gdt,domain.limit);
        cpu->set_cr0(cpu->cr0() & ~paging_bit);
        cpu->set_cr3(domain.dos_cr3);
        domain.active = FALSE;
        observe("wow-domain-left");
    }
}
static BOOL eligible(const mvdm_cpu_access *cpu) {
    return cpu && (cpu->cr0() & 1) && !cpu->twenty_bit_wrapping();
}
int mvdm_softpc_wow_page_domain_reenter_protected(void) {
    if (!domain.host) return TRUE;
    const mvdm_cpu_access *cpu = mvdm_cpu_access_current();
    if (domain.host != compat_host_context_current() || !compat_host_context_active(domain.host) ||
        !eligible(cpu)) return FALSE;
    if (domain.active) return (cpu->cr0() & paging_bit) && cpu->cr3() == domain.directory;
    if (domain.dos_gdt != cpu->gdt_base() || cpu->paging()) return FALSE;
    cpu->set_cr3(domain.directory);
    cpu->set_cr0(cpu->cr0() | paging_bit);
    if (domain.selected) refresh_gdt(cpu);
    domain.active = TRUE;
    observe("wow-domain-reentered");
    return TRUE;
}
static void sweep(BOOL keep_live) {
    for (unsigned i = 0; i < ARRAYSIZE(domain.buckets); ++i) {
        window_record **link = domain.buckets+i;
        while (*link) {
            window_record *item = *link;
            if (keep_live && IsWindow((HWND)item->window)) link = &item->next;
            else { *link = item->next; free(item); }
        }
    }
}
static void teardown(void *unused) {
    (void)unused;
    mvdm_softpc_wow_page_domain_leave_protected();
    compat_wow_shared_clock_stop(&domain.clock);
    sweep(FALSE);
    const mvdm_cpu_access *cpu = mvdm_cpu_access_current();
    if (domain.physical_clock) cpu->remove_virtual_memory(domain.physical_clock);
    compat_wow_shared_clock_dispose(&domain.clock);
    if (domain.directory) cpu->free_virtual_memory(domain.directory);
    ZeroMemory(&domain,sizeof domain);
}
int mvdm_softpc_wow_page_domain_enter(void) {
    if (domain.host) return mvdm_softpc_wow_page_domain_reenter_protected();
    compat_host_context *host = compat_host_context_current();
    const mvdm_cpu_access *cpu = mvdm_cpu_access_current();
    if (!compat_host_context_active(host) || !eligible(cpu) || cpu->paging()) return FALSE;
    ULONG bytes = cpu->memory_size(), tables = 1 + ((bytes-1) >> 22);
    USHORT limit = cpu->gdt_limit();
    if (tables > (clock_va >> 22) || limit < 63 || bytes <= limit || cpu->gdt_base() >= bytes-limit) return FALSE;
    observe("wow-domain-create-begin");
    domain.host = host;
    domain.limit = limit;
    domain.dos_gdt = cpu->gdt_base();
    domain.dos_cr3 = cpu->cr3();
    ULONG total = (tables+3)*PAGE_BYTES + 1 + limit;
    if (!compat_wow_shared_clock_allocate(&domain.clock) ||
        cpu->allocate_virtual_memory(&domain.directory,total,TRUE) < 0 ||
        cpu->add_virtual_memory((ULONG)domain.clock.page,PAGE_BYTES,&domain.physical_clock) < 0 ||
        !compat_wow_shared_clock_start(&domain.clock) || !compat_host_context_register(host,teardown,NULL)) {
        observe("wow-domain-create-failed");
        teardown(NULL);
        return FALSE;
    }
    ULONG *dir = (ULONG *)cpu->physical_pointer(domain.directory), *pages = dir+1024;
    ZeroMemory(dir,total);
    for (ULONG i = 0; i <= tables; ++i)
        dir[i == tables ? clock_va >> 22 : i] = (domain.directory + PAGE_BYTES*(i+1)) | 7;
    for (ULONG i = 0; i < bytes/PAGE_BYTES; ++i) pages[i] = (i << 12) | 7;
    pages[tables*1024 + (clock_va/PAGE_BYTES)%1024] = domain.physical_clock | 5;
    domain.guest_teb=domain.directory+(tables+2)*PAGE_BYTES;
    *(ULONG *)cpu->physical_pointer(domain.guest_teb+0x18) = domain.guest_teb;
    if (!mvdm_softpc_wow_page_domain_reenter_protected()) return FALSE;
    observe("wow-domain-entered");
    return TRUE;
}
static window_record **slot(USHORT id) {
    window_record **entry = &domain.buckets[LOBYTE(id) ^ HIBYTE(id)];
    for (; *entry && LOWORD((*entry)->window) != id; entry = &(*entry)->next) {}
    return entry;
}
static BOOL lock_windows(void) {
    if (domain.host && domain.host == compat_host_context_current()) {
        AcquireSRWLockExclusive(&domain.lock);
        return TRUE;
    }
    SetLastError(ERROR_INVALID_STATE);
    return FALSE;
}
int mvdm_softpc_wow_page_domain_refresh_window(ULONG full) {
    DWORD error = GetLastError();
    USHORT index = LOWORD(full);
    if (!index || !lock_windows()) return FALSE;
    BOOL ok = FALSE;
    if (IsWindow((HWND)full)) {
        if (GetDesktopWindow() == (HWND)full) sweep(TRUE);
        window_record **p=slot(index);
        if (!*p) *p = calloc(1,sizeof(window_record));
        ok = !!*p;
        if(ok)(*p)->window=full;
        else error = ERROR_OUTOFMEMORY;
    } else error = ERROR_INVALID_WINDOW_HANDLE;
    ReleaseSRWLockExclusive(&domain.lock);
    SetLastError(error);
    return ok;
}
ULONG mvdm_softpc_wow_page_domain_window_handle(USHORT index) {
    DWORD error = GetLastError();
    if (!lock_windows()) return 0;
    window_record **p=slot(index);
    window_record *w = *p;
    ULONG full = w ? w->window : 0;
    if(w&&!IsWindow((HWND)full)){
        *p=w->next;
        free(w);
        full=0;
    }
    ReleaseSRWLockExclusive(&domain.lock);
    SetLastError(error);
    return full;
}
int mvdm_softpc_wow_page_domain_client_desktop_ready(void) {
    return mvdm_softpc_wow_page_domain_active() && domain.selected &&
        mvdm_softpc_wow_page_domain_refresh_window((ULONG)GetDesktopWindow());
}
