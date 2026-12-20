#include <windows.h>
#include <winternl.h>
#include "include/mvdm_softpc_wow_page_domain.h"
#include <stdint.h>
#include "compat/include/wow_shared_clock.h"

#include <stdlib.h>

#include "compat/include/host_context.h"
#include "compat/include/mvdm_softpc_observation.h"

#include "compat/include/mvdm_cpu_access.h"

#define MVDM_SOFTPC_PAGE_BYTES 4096u
#define MVDM_SOFTPC_PAGE_PRESENT_USER 7u
#define MVDM_SOFTPC_PAGE_PRESENT_USER_READ 5u
#define MVDM_SOFTPC_CR0_PG 0x80000000u
#define MVDM_SOFTPC_SHARED_CLOCK_LINEAR 0x7ffe0000u
#define MVDM_SOFTPC_GDT_ENTRY_BYTES 8u
#define MVDM_SOFTPC_KGDT_R3_DATA 0x20u
#define MVDM_SOFTPC_KGDT_R3_TEB 0x38u
#define MVDM_SOFTPC_TEB_BYTES 4096u
/* These are offsets read from the pinned immutable USER.EXE profile, not
 * inferred from a modern host TEB. */
#define MVDM_SOFTPC_TEB_SELF 0x18u
#define MVDM_SOFTPC_TEB_EXPECTED_WINDOWS_VERSION 0x50u

/* The deployed USER16 calls WOW32. Keep generation tokens private to the
 * serialized host runtime. USER32 alone owns HWND relationships and geometry.
 * Each slot starts with its current generation (if any), followed only by
 * withdrawn generations that are still held by callers. */
typedef struct window_record {
    struct window_record *next;
    ULONG window, token, process_id, thread_id, references;
    BOOL managed, retired, retained;
    mvdm_softpc_wow_window_words_view words;
    void *host_storage;
    mvdm_softpc_wow_host_window_dispose dispose_host_storage;
} window_record;

typedef struct mvdm_softpc_wow_page_domain {
    compat_host_context *owner;
    ULONG table_allocation;
    ULONG table_bytes;
    ULONG clock_intel_address;
    compat_wow_shared_clock clock;
    ULONG directory;
    ULONG guest_teb, desktop_handle;
    ULONG wow_gdt;
    ULONG dosx_gdt;
    USHORT dosx_gdt_limit;
    int wow_context_selected;
    int active;

    window_record *slots[65536];
    ULONG callback[2], sequence;
} mvdm_softpc_wow_page_domain;

static mvdm_softpc_wow_page_domain domain;

static window_record *lookup(ULONG token)
{
    window_record *p = domain.slots[LOWORD(token)];
    while (p && p->token != token) p = p->next;
    return p;
}

static void dispose_record(window_record *p)
{
    DWORD saved = GetLastError();
    if (p->host_storage) p->dispose_host_storage(p->host_storage);
    HeapFree(GetProcessHeap(), 0, p);
    SetLastError(saved);
}

static void collect(window_record *p)
{
    window_record **link;
    if (!p->retired || p->retained || p->references) return;
    link = &domain.slots[LOWORD(p->token)];
    while (*link != p) link = &(*link)->next;
    *link = p->next;
    dispose_record(p);
}

/* Default-off lifecycle evidence for the finite S41 binding.  The existing
 * scalar observer performs no I/O unless its report-path environment variable
 * is explicitly set; no guest address, descriptor, page or session state is
 * read or changed by this call. */
static void page_domain_report(char const *stage)
{
    mvdm_softpc_report_dpmi_mode_state(stage, (unsigned long)mvdm_cpu_access_current()->cr0(),
        (unsigned long)mvdm_cpu_access_current()->cr3(), 0u, 0u, 0u, 0u);
}

static void page_domain_dispose(void *context)
{
    mvdm_softpc_wow_page_domain *value = context;
    unsigned index;

    mvdm_softpc_wow_page_domain_leave_protected();
    compat_wow_shared_clock_stop(&value->clock);
    for (index = 0; index < ARRAYSIZE(value->slots); ++index) {
        window_record *p;
        while ((p = value->slots[index]) != NULL) {
            value->slots[index] = p->next;
            dispose_record(p);
        }
    }
    if (value->clock_intel_address != 0u)
        (void)mvdm_cpu_access_current()->remove_virtual_memory(value->clock_intel_address);
    compat_wow_shared_clock_dispose(&value->clock);
    if (value->table_allocation != 0u)
        (void)mvdm_cpu_access_current()->free_virtual_memory(value->table_allocation);
    if (value->guest_teb != 0u)
        (void)mvdm_cpu_access_current()->free_virtual_memory(value->guest_teb);
    if (value->wow_gdt != 0u)
        (void)mvdm_cpu_access_current()->free_virtual_memory(value->wow_gdt);
    ZeroMemory(value, sizeof(*value));
}

static void page_domain_store_descriptor(ULONG gdt, ULONG selector,
    ULONG base, ULONG limit)
{
    ULONG offset = selector & ~7u;
    ULONG low = (limit & 0xffffu) | ((base & 0xffffu) << 16);
    ULONG high = ((base >> 16) & 0xffu) | 0x0000f200u |
        (((limit >> 16) & 0xfu) << 16) | (base & 0xff000000u);

    if (limit > 0xffffu) high |= 0x00c00000u; /* G=1, default 32-bit */

    mvdm_cpu_access_current()->store_dword(gdt + offset, low);
    mvdm_cpu_access_current()->store_dword(gdt + offset + 4u, high);
}

static int page_domain_create_client_view(void)
{
    if (mvdm_cpu_access_current()->allocate_virtual_memory(&domain.guest_teb,
            MVDM_SOFTPC_TEB_BYTES, TRUE) < 0) return 0;
    mvdm_cpu_access_current()->fill_bytes(domain.guest_teb, 0, MVDM_SOFTPC_TEB_BYTES);
    mvdm_cpu_access_current()->store_dword(domain.guest_teb + MVDM_SOFTPC_TEB_SELF, domain.guest_teb);
    domain.desktop_handle = HandleToULong(GetDesktopWindow());
    return domain.desktop_handle != 0;
}

static int page_domain_create_wow_gdt(void)
{
    ULONG address = 0u;
    ULONG source = mvdm_cpu_access_current()->gdt_base();
    USHORT limit = mvdm_cpu_access_current()->gdt_limit();
    ULONG bytes;
    ULONG allocation_bytes;
    uint8_t *image;
    NTSTATUS status;

    if (source == 0u || limit < MVDM_SOFTPC_KGDT_R3_TEB + 7u) return 0;
    bytes = (ULONG)limit + 1u;
    allocation_bytes = (bytes + MVDM_SOFTPC_PAGE_BYTES - 1u) &
        ~(MVDM_SOFTPC_PAGE_BYTES - 1u);
    if (allocation_bytes < bytes) return 0;
    image = HeapAlloc(GetProcessHeap(), 0u, bytes);
    if (image == NULL) return 0;
    status = mvdm_cpu_access_current()->allocate_virtual_memory(&address, allocation_bytes, TRUE);
    if (status < 0) {
        HeapFree(GetProcessHeap(), 0u, image);
        return 0;
    }
    domain.wow_gdt = address;
    domain.dosx_gdt = source;
    domain.dosx_gdt_limit = limit;
    mvdm_cpu_access_current()->load_bytes(source, image, bytes);
    mvdm_cpu_access_current()->store_bytes(address, image, bytes);
    HeapFree(GetProcessHeap(), 0u, image);
    page_domain_store_descriptor(address, MVDM_SOFTPC_KGDT_R3_DATA, 0u,
        0xffffffffu);
    page_domain_store_descriptor(address, MVDM_SOFTPC_KGDT_R3_TEB,
        domain.guest_teb, MVDM_SOFTPC_TEB_BYTES - 1u);
    return 1;
}

static int page_domain_create(compat_host_context *owner)
{
    ULONG sas_bytes = mvdm_cpu_access_current()->memory_size();
    ULONG identity_tables;
    ULONG table_pages;
    ULONG index;
    ULONG allocation;
    ULONG clock_table;
    NTSTATUS status;

    page_domain_report("wow-domain-create-begin");
    /* The fixed USER clock mapping is above the one-megabyte A20 boundary.
     * DOSX owns the real-mode-to-protected-mode A20 transition; accepting a
     * wrapped SAS view here would silently bind 7FFE:0000 to the wrong page. */
    if (mvdm_cpu_access_current()->twenty_bit_wrapping() || sas_bytes == 0u ||
        (sas_bytes & (MVDM_SOFTPC_PAGE_BYTES - 1u)) != 0u)
        return 0;
    identity_tables = (sas_bytes + 0x3fffffu) >> 22;
    table_pages = 2u + identity_tables;
    if (table_pages > 0xffffffffu / MVDM_SOFTPC_PAGE_BYTES)
        return 0;
    domain.table_bytes = table_pages * MVDM_SOFTPC_PAGE_BYTES;
    allocation = 0u;
    status = mvdm_cpu_access_current()->allocate_virtual_memory(&allocation, domain.table_bytes, TRUE);
    if (status < 0) goto fail;
    domain.table_allocation = allocation;
    domain.directory = allocation;
    mvdm_cpu_access_current()->fill_bytes(allocation, 0u, domain.table_bytes);
    for (index = 0u; index < identity_tables; ++index) {
        ULONG table = allocation + MVDM_SOFTPC_PAGE_BYTES * (1u + index);
        ULONG first = index << 22;
        ULONG count = sas_bytes - first;
        ULONG page;

        if (count > 0x400000u) count = 0x400000u;
        mvdm_cpu_access_current()->store_dword(allocation + index * 4u,
            table | MVDM_SOFTPC_PAGE_PRESENT_USER);
        for (page = 0u; page < (count >> 12); ++page)
            mvdm_cpu_access_current()->store_dword(table + page * 4u,
                (first + page * MVDM_SOFTPC_PAGE_BYTES) |
                MVDM_SOFTPC_PAGE_PRESENT_USER);
    }
    page_domain_report("wow-domain-identity-ready");
    page_domain_report("wow-domain-clock-allocate");
    if (!compat_wow_shared_clock_allocate(&domain.clock)) goto fail;
    page_domain_report("wow-domain-clock-allocated");
    page_domain_report("wow-domain-clock-register");
    status = mvdm_cpu_access_current()->add_virtual_memory((ULONG)(ULONG_PTR)domain.clock.page,
        MVDM_SOFTPC_PAGE_BYTES, &domain.clock_intel_address);
    if (status < 0) goto fail;
    page_domain_report("wow-domain-clock-registered");
    clock_table = allocation + MVDM_SOFTPC_PAGE_BYTES * (1u + identity_tables);
    mvdm_cpu_access_current()->store_dword(allocation + ((MVDM_SOFTPC_SHARED_CLOCK_LINEAR >> 22) * 4u),
        clock_table | MVDM_SOFTPC_PAGE_PRESENT_USER);
    mvdm_cpu_access_current()->store_dword(clock_table +
        (((MVDM_SOFTPC_SHARED_CLOCK_LINEAR >> 12) & 1023u) * 4u),
        domain.clock_intel_address | MVDM_SOFTPC_PAGE_PRESENT_USER_READ);
    page_domain_report("wow-domain-clock-ready");
    if (!compat_wow_shared_clock_start(&domain.clock)) goto fail;
    page_domain_report("wow-domain-thread-ready");
    if (!page_domain_create_client_view() ||
            !page_domain_create_wow_gdt())
        goto fail;
    page_domain_report("wow-domain-view-ready");
    domain.owner = owner;
    if (!compat_host_context_register(owner, page_domain_dispose, &domain)) goto fail;
    domain.active = 1;
    return 1;
fail:
    page_domain_report("wow-domain-create-failed");
    page_domain_dispose(&domain);
    return 0;
}

int mvdm_softpc_wow_page_domain_enter(void)
{
    compat_host_context *owner = compat_host_context_current();

    if (owner == NULL || !compat_host_context_valid(owner) || (mvdm_cpu_access_current()->cr0() & 1u) == 0u)
        return 0;
    if (!domain.active && !page_domain_create(owner)) return 0;
    if (domain.owner != owner) return 0;
    mvdm_cpu_access_current()->set_cr3(domain.directory);
    mvdm_cpu_access_current()->set_cr0(mvdm_cpu_access_current()->cr0() | MVDM_SOFTPC_CR0_PG);
    if (domain.wow_context_selected)
        mvdm_cpu_access_current()->set_gdt(domain.wow_gdt, domain.dosx_gdt_limit);
    page_domain_report("wow-domain-entered");
    return 1;
}

void mvdm_softpc_wow_page_domain_leave_protected(void)
{
    if (domain.wow_context_selected && mvdm_cpu_access_current()->gdt_base() == domain.wow_gdt) {
        mvdm_cpu_access_current()->set_gdt(domain.dosx_gdt, domain.dosx_gdt_limit);
    }
    if (domain.active && (mvdm_cpu_access_current()->cr0() & MVDM_SOFTPC_CR0_PG) != 0u)
        mvdm_cpu_access_current()->set_cr0(mvdm_cpu_access_current()->cr0() & ~MVDM_SOFTPC_CR0_PG);
    page_domain_report("wow-domain-left");
}

int mvdm_softpc_wow_page_domain_reenter_protected(void)
{
    if (!domain.active) return 1;
    if ((mvdm_cpu_access_current()->cr0() & 1u) == 0u) return 0;
    mvdm_cpu_access_current()->set_cr3(domain.directory);
    mvdm_cpu_access_current()->set_cr0(mvdm_cpu_access_current()->cr0() | MVDM_SOFTPC_CR0_PG);
    /* The native NT user GDT survives a DOSX real-mode excursion. Our
     * temporary DOSX view must likewise not revoke the already selected
     * WOW flat/TEB selectors when the original protected caller resumes. */
    if (domain.wow_context_selected)
        mvdm_cpu_access_current()->set_gdt(domain.wow_gdt, domain.dosx_gdt_limit);
    page_domain_report("wow-domain-reentered");
    return 1;
}

int mvdm_softpc_wow_page_domain_owns_gdt(unsigned long dosx_gdt)
{
    return domain.active && domain.wow_context_selected &&
        domain.owner == compat_host_context_current() &&
        domain.dosx_gdt == dosx_gdt &&
        mvdm_cpu_access_current()->gdt_base() == domain.wow_gdt &&
        mvdm_cpu_access_current()->cr3() == domain.directory &&
        (mvdm_cpu_access_current()->cr0() & MVDM_SOFTPC_CR0_PG) != 0u;
}

int mvdm_softpc_wow_page_domain_active(void)
{
    return domain.active;
}

int mvdm_softpc_wow_page_domain_activate_wow_context(void)
{
    if (!domain.active || domain.wow_gdt == 0u ||
        (mvdm_cpu_access_current()->cr0() & MVDM_SOFTPC_CR0_PG) == 0u) return 0;
    mvdm_cpu_access_current()->set_gdt(domain.wow_gdt, domain.dosx_gdt_limit);
    domain.wow_context_selected = 1;
    page_domain_report("wow-domain-wow-gdt-active");
    return 1;
}

int mvdm_softpc_wow_page_domain_set_expected_windows_version(
    unsigned long version)
{
    /* queue.c::xxxInitTask owns the value. This narrow write only carries
     * that already-selected task value into USER16's original client TEB; it
     * neither selects a compatibility version nor introduces a task table. */
    if (!domain.active || domain.owner != compat_host_context_current() ||
        !(mvdm_cpu_access_current()->cr0() & MVDM_SOFTPC_CR0_PG) || mvdm_cpu_access_current()->cr3() != domain.directory)
        return 0;
    mvdm_cpu_access_current()->store_dword(domain.guest_teb + MVDM_SOFTPC_TEB_EXPECTED_WINDOWS_VERSION,
        (ULONG)version);
    return 1;
}

static int page_domain_user_context(void)
{
    return domain.active &&
        domain.owner == compat_host_context_current() &&
        (mvdm_cpu_access_current()->cr0() & MVDM_SOFTPC_CR0_PG) && mvdm_cpu_access_current()->cr3() == domain.directory;
}

int mvdm_softpc_wow_page_domain_client_desktop_ready(void)
{
    return domain.desktop_handle && page_domain_user_context();
}

static window_record *current(WORD index)
{
    window_record *p = domain.slots[index];
    if (!p || p->retired) return NULL;
    if (p->managed || IsWindow((HWND)(ULONG_PTR)p->window)) return p;
    p->retired = TRUE;
    collect(p);
    return NULL;
}

static window_record *sample(ULONG window, BOOL managed,
    const mvdm_softpc_wow_window_words_view *words)
{
    HWND hwnd = (HWND)(ULONG_PTR)window;
    WORD slot = LOWORD(window);
    DWORD pid, tid;
    window_record *p;
    WINDOWINFO info = {sizeof(info)};
    if (!slot || slot == 0xffff || !page_domain_user_context() ||
            !(tid = GetWindowThreadProcessId(hwnd, &pid)) || !GetWindowInfo(hwnd, &info))
        return NULL;
    p = current(slot);
    if (p) {
        if (p->window != window || (p->managed && managed)) return NULL;
    } else {
        p = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*p));
        if (!p) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return NULL; }
        do { p->token = MAKELONG(slot, ++domain.sequence); } while (lookup(p->token));
        p->window = window;
        p->process_id = pid;
        p->thread_id = tid;
        p->next = domain.slots[slot];
        domain.slots[slot] = p;
    }
    if (managed) p->managed = TRUE;
    if (words) p->words = *words;
    p->words.style = info.dwStyle;
    p->words.exstyle = info.dwExStyle;
    p->words.module = GetWindowLongA(hwnd, GWL_HINSTANCE);
    return p;
}

int mvdm_softpc_wow_page_domain_refresh_window(ULONG window)
{
    return sample(window, FALSE, NULL) != NULL;
}

int mvdm_softpc_wow_page_domain_publish_handle(ULONG window,
    const mvdm_softpc_wow_window_words_view *words)
{
    return window != domain.desktop_handle && sample(window, TRUE, words) != NULL;
}

int mvdm_softpc_wow_page_domain_cancel_native_adoption(ULONG window, ULONG backing)
{
    window_record *p;
    if (!page_domain_user_context() || !(p = lookup(backing)) || p->retired ||
            !p->managed || p->window != window) return 0;
    p->managed = FALSE;
    return 1;
}

int mvdm_softpc_wow_page_domain_retire_handle(WORD index, ULONG *retained)
{
    window_record *p;
    if (!page_domain_user_context() || !(p = domain.slots[index]) ||
            p->retired || p->window == domain.desktop_handle) return 0;
    p->retired = TRUE;
    if (retained) {
        p->retained = TRUE;
        *retained = p->token;
    } else collect(p);
    return 1;
}

ULONG mvdm_softpc_wow_page_domain_window_handle(WORD index)
{
    window_record *p;
    if (!page_domain_user_context()) return 0;
    if (index == LOWORD(domain.desktop_handle)) return domain.desktop_handle;
    p = current(index);
    return p ? p->window : 0;
}

ULONG mvdm_softpc_wow_page_domain_borrow_window(ULONG window)
{
    window_record *p;
    if (!page_domain_user_context()) return 0;
    p = current(LOWORD(window));
    if (!p && window == domain.desktop_handle) p = sample(window, FALSE, NULL);
    if (!p || p->window != window) return 0;
    ++p->references;
    return p->token;
}

int mvdm_softpc_wow_page_domain_release_window(ULONG token)
{
    window_record *p = lookup(token);
    if (!p || !p->references) return 0;
    --p->references;
    collect(p);
    return 1;
}

int mvdm_softpc_wow_page_domain_release_retained_window(ULONG token)
{
    window_record *p = lookup(token);
    if (!p || !p->retained) return 0;
    p->retained = FALSE;
    collect(p);
    return 1;
}

int mvdm_softpc_wow_page_domain_bind_window_host_storage(unsigned long backing,
    void *storage, mvdm_softpc_wow_host_window_dispose dispose)
{
    window_record *borrow;
    if (!page_domain_user_context() || !storage || !dispose ||
            !(borrow = lookup(backing)) || !borrow->references ||
            borrow->retired || borrow->host_storage) return 0;
    borrow->host_storage = storage;
    borrow->dispose_host_storage = dispose;
    return 1;
}

int mvdm_softpc_wow_page_domain_retain_host_window(unsigned long backing, void *storage)
{
    window_record *borrow;
    if (!page_domain_user_context() || !storage ||
            !(borrow = lookup(backing)) ||
            borrow->host_storage != storage || borrow->references == 0xffffffffu)
        return 0;
    ++borrow->references;
    return 1;
}

void *mvdm_softpc_wow_page_domain_window_host_storage(unsigned long backing)
{
    window_record *borrow;
    if (!page_domain_user_context() ||
            !(borrow = lookup(backing)) || !borrow->references)
        return NULL;
    return borrow->host_storage;
}

int mvdm_softpc_wow_page_domain_read_window_identity(unsigned long backing,
    unsigned long *process_id, unsigned long *thread_id)
{
    window_record *borrow;
    if (!page_domain_user_context() || !process_id || !thread_id ||
            !(borrow = lookup(backing)) || !borrow->references ||
            !borrow->process_id || !borrow->thread_id) return 0;
    *process_id = borrow->process_id;
    *thread_id = borrow->thread_id;
    return 1;
}

int mvdm_softpc_wow_page_domain_read_window_words_view(ULONG token,
    mvdm_softpc_wow_window_words_view *view)
{
    window_record *p;
    if (!page_domain_user_context() || !view || !(p = lookup(token)) || !p->references) return 0;
    *view = p->words;
    return 1;
}

/* WM_CREATE may switch tasks before the WW has a generation. Each callback
 * pins its own receiver until pop. A suspended task saves just the pair. */
int mvdm_softpc_wow_page_domain_callback_window(ULONG window, ULONG saved[2])
{
    ULONG token;
    if (!saved || !(token = mvdm_softpc_wow_page_domain_borrow_window(window))) return 0;
    CopyMemory(saved, domain.callback, sizeof(domain.callback));
    domain.callback[0] = window;
    domain.callback[1] = token;
    return 1;
}

int mvdm_softpc_wow_page_domain_restore_callback(const ULONG saved[2])
{
    ULONG token = domain.callback[1];
    if (!saved || !page_domain_user_context() || !token) return 0;
    CopyMemory(domain.callback, saved, sizeof(domain.callback));
    return mvdm_softpc_wow_page_domain_release_window(token);
}

int mvdm_softpc_wow_page_domain_borrow_callback_window(ULONG window, ULONG *backing)
{
    window_record *p;
    if (!backing) { SetLastError(ERROR_INVALID_PARAMETER); return 0; }
    if (!page_domain_user_context()) { SetLastError(ERROR_INVALID_STATE); return 0; }
    if (!window || window != domain.callback[0]) { *backing = 0; return 1; }
    if (!(p = lookup(domain.callback[1])) || p->window != window) {
        SetLastError(ERROR_INVALID_STATE); return 0;
    }
    ++p->references;
    *backing = p->token;
    return 1;
}

int mvdm_softpc_wow_page_domain_exchange_client_context(
    ULONG *previous_callback, ULONG version, const ULONG next_callback[2])
{
    ULONG next[2] = {0};
    window_record *p;
    if (next_callback) CopyMemory(next, next_callback, sizeof(next));
    if (!page_domain_user_context() || ((next[0] || next[1]) &&
            (!(p = lookup(next[1])) || p->window != next[0] || (!p->references && !p->retained)))) {
        SetLastError(ERROR_INVALID_STATE); return 0;
    }
    if (previous_callback) CopyMemory(previous_callback, domain.callback, sizeof(next));
    CopyMemory(domain.callback, next, sizeof(next));
    mvdm_cpu_access_current()->store_dword(domain.guest_teb + MVDM_SOFTPC_TEB_EXPECTED_WINDOWS_VERSION, version);
    return 1;
}
