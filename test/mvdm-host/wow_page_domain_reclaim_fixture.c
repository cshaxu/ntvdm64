/* Test-only failed decommit boundary. Compile the production page-domain
 * translation unit unchanged except for this one unavailable-operation leaf.
 * Successful frees still execute original nt_mem; no production fault hook. */
#include <windows.h>
#include <stdio.h>
#include "compat/include/mvdm_cpu_access.h"

extern LONG VdmFreeVirtualMemory(ULONG address);
static ULONG failed_address;
static unsigned failure_calls, free_attempts;
static ULONGLONG collector_linear_reads, collector_scalar_reads;
static BYTE *__cdecl wow_fixture_linear_pointer(ULONG address)
{ ++collector_linear_reads; return mvdm_cpu_access_current()->linear_pointer(address); }
static ULONG __cdecl wow_fixture_scalar_read(ULONG address)
{ ++collector_scalar_reads; return mvdm_cpu_access_current()->read_dword(address); }
void __cdecl wow_fixture_collect_read_counts(ULONGLONG *linear, ULONGLONG *scalar)
{
    *linear = collector_linear_reads; *scalar = collector_scalar_reads;
    collector_linear_reads = collector_scalar_reads = 0;
}


void __cdecl wow_fixture_fail_window_free(ULONG address)
{
    failed_address = address;
    failure_calls = free_attempts = 0;
}

unsigned __cdecl wow_fixture_window_free_failures(void)
{
    return failure_calls;
}

static LONG wow_fixture_free_memory(ULONG address)
{
    ++free_attempts;
    if (failed_address && (address == failed_address || failed_address == MAXDWORD)) {
        ++failure_calls;
        return (LONG)0xc0000001u;
    }
    return VdmFreeVirtualMemory(address);
}

static const mvdm_cpu_access *wow_fixture_cpu_current(void)
{
    static mvdm_cpu_access provider;
    /* Provider is immutable after install; this fixture runs on the CPU
     * owner. Do not copy its complete table for every observed DWORD. */
    if (provider.free_virtual_memory) return &provider;
    provider = *mvdm_cpu_access_current();
    provider.free_virtual_memory = wow_fixture_free_memory;
#ifdef WOW_COLLECT_READ_PROBE
    provider.linear_pointer = wow_fixture_linear_pointer;
    provider.read_dword = wow_fixture_scalar_read;
#endif
    return &provider;
}
static unsigned menu_heap_fail_at, menu_heap_calls;
static LPVOID WINAPI menu_fixture_heap_alloc(HANDLE heap, DWORD flags, SIZE_T bytes)
{
    if (menu_heap_fail_at && ++menu_heap_calls == menu_heap_fail_at) return NULL;
    return HeapAlloc(heap, flags, bytes);
}
#define HeapAlloc menu_fixture_heap_alloc
#define mvdm_cpu_access_current wow_fixture_cpu_current
#include "compat/mvdm_softpc_wow_page_domain.c"
#undef mvdm_cpu_access_current
#undef HeapAlloc
unsigned __cdecl wow_fixture_window_free_attempts(void) { return free_attempts; }
unsigned __cdecl wow_fixture_window_record_bytes(void) { return sizeof(mvdm_softpc_wow_window_borrow); }


/* Metadata-only index collision test: never dereference these synthetic guest
 * addresses. Real backing retirement/free failures are exercised separately. */
int __cdecl wow_fixture_window_index_collision(void)
{
    mvdm_softpc_wow_window_borrow *records[3] = {0};
    ULONG addresses[3] = {0}, address;
    unsigned count = 0, i, bucket = window_bucket(0xf0000000u);
    int passed = 0;
    for (address = 0xf0000000u; address < 0xff000000u && count < 3; address += 4096u) {
        if (window_bucket(address) != bucket || window_borrow_find(address)) continue;
        records[count] = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*records[count]));
        if (!records[count]) goto done;
        records[count]->backing = addresses[count] = address;
        window_index_insert(records[count]);
        ++count;
    }
    if (count != 3) goto done;
    for (i = 0; i < 3; ++i)
        if (window_borrow_find(addresses[i]) != records[i]) goto done;
    dispose_window_borrow(records[1]); records[1] = NULL;
    if (window_borrow_find(addresses[1]) ||
            window_borrow_find(addresses[0]) != records[0] ||
            window_borrow_find(addresses[2]) != records[2]) goto done;
    records[1] = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*records[1]));
    if (!records[1]) goto done;
    records[1]->backing = addresses[1];
    window_index_insert(records[1]);
    if (window_borrow_find(addresses[1]) != records[1]) goto done;
    passed = 1;
done:
    for (i = 0; i < 3; ++i) if (records[i]) dispose_window_borrow(records[i]);
    for (i = 0; i < count; ++i) if (window_borrow_find(addresses[i])) passed = 0;
    if (passed) fprintf(stderr, "WINDOW_INDEX_COLLISION exact=3 middle_remove=1 address_reuse=1 empty=1\n");
    return passed;
}

int __cdecl wow_fixture_class_index_fault(void)
{
    ULONG values[48] = {0}, first = 0, second = 0, third = 0, reuse = 0, i, j, k;
    mvdm_softpc_wow_class_allocation *held;
    for (i = 0; i < 48; ++i) {
        values[i] = mvdm_softpc_wow_page_domain_publish_named_class(0x123, 0, 0, 0, 0, 0, 0, 0, 0, 0, "IndexFixture", 13);
        if (!values[i] || !page_domain_class_allocation(values[i])) return 0;
    }
    for (i = 0; i < 48 && !third; ++i) for (j = i + 1; j < 48 && !third; ++j)
        for (k = j + 1; k < 48; ++k)
            if ((((values[i] - domain.client_delta) >> 12u) ^ ((values[i] - domain.client_delta) >> 22u)) % 16u == (((values[j] - domain.client_delta) >> 12u) ^ ((values[j] - domain.client_delta) >> 22u)) % 16u &&
                (((values[i] - domain.client_delta) >> 12u) ^ ((values[i] - domain.client_delta) >> 22u)) % 16u == (((values[k] - domain.client_delta) >> 12u) ^ ((values[k] - domain.client_delta) >> 22u)) % 16u) {
                first = values[i]; second = values[j]; third = values[k]; break;
            }
    if (!third) return 0;
    held = page_domain_class_allocation(second);
    wow_fixture_fail_window_free(second - domain.client_delta);
    if (!held || mvdm_softpc_wow_page_domain_retire_class(second) ||
            wow_fixture_window_free_failures() != 1 || page_domain_class_allocation(second) != held ||
            !page_domain_class_allocation(first) || !page_domain_class_allocation(third)) return 0;
    wow_fixture_fail_window_free(0);
    if (!mvdm_softpc_wow_page_domain_retire_class(second) || page_domain_class_allocation(second) ||
            !page_domain_class_allocation(first) || !page_domain_class_allocation(third)) return 0;
    for (i = 0; i < 48; ++i) if (values[i] == second) { values[i] = 0; break; }
    reuse = mvdm_softpc_wow_page_domain_publish_named_class(0x123, 0, 0, 0, 0, 0, 0, 0, 0, 0, "IndexFixture", 13);
    if (!reuse || !page_domain_class_allocation(reuse)) return 0;
    fprintf(stderr, "CLASS_INDEX_FAULT collisions=3 failure_retained=1 freed_missing=1 reused_address=%d\n", reuse == second);
    if (!mvdm_softpc_wow_page_domain_retire_class(reuse)) return 0;
    for (i = 0; i < 48; ++i) if (values[i] && !mvdm_softpc_wow_page_domain_retire_class(values[i])) return 0;
    return 1;
}

/* Session disposal owns final class storage. Test both the canonical list and
 * any derived lookup index when the latter is present. */
int __cdecl wow_fixture_class_storage_empty(void)
{
    if (class_allocations) return 0;
    if (window_borrows) return 0;
    {
        unsigned i;
        for (i = 0; i < WINDOW_INDEX_BUCKETS; ++i)
            if (window_index[i]) return 0;
    }
#ifdef CLASS_INDEX_BUCKETS
    {
        unsigned i;
        for (i = 0; i < CLASS_INDEX_BUCKETS; ++i)
            if (class_index[i]) return 0;
    }
#endif
    return 1;
}

/* Exact copied graph tests; these identities never enter native USER. */
int __cdecl wow_fixture_menu_retirement_batch(void)
{
    ULONG ids[3], slot, i, mode, low, high, items;
    mvdm_softpc_wow_menu_observation views[3];
    mvdm_softpc_wow_menu_query_item values[3];
    mvdm_softpc_wow_menu_retirement requests[3];
    int ok = 0;
    for (slot = 0x6000, i = 0; slot < 0xffff && i < 3; ++slot)
        if (!domain.guest_windows[slot] && !domain.guest_menus[slot]) ids[i++] = 0x45670000u | slot;
    if (i != 3) return 0;
    for (mode = 0; mode < 8; ++mode) {
        ZeroMemory(views, sizeof(views)); ZeroMemory(values, sizeof(values));
        ZeroMemory(requests, sizeof(requests));
        for (i = 0; i < 3; ++i) {
            views[i].menu = requests[i].menu = ids[i];
            views[i].first_item = i; views[i].item_count = 1;
            views[i].local_state = mode == 2 || mode == 3 ? 0 : 1;
            if (i) values[i].submenu = ids[i-1];
        }
        if (!mvdm_softpc_wow_page_domain_publish_menus(3, views, 3, values)) goto done;
        if (mode == 0) {
            requests[1].menu = ids[0];
            if (mvdm_softpc_wow_page_domain_retire_menus(3, requests) ||
                    GetLastError() != ERROR_INVALID_PARAMETER) goto done;
            requests[1].menu = ids[1];
            requests[0].menu ^= 0x10000u;
            if (mvdm_softpc_wow_page_domain_retire_menus(3, requests) ||
                    GetLastError() != ERROR_INVALID_MENU_HANDLE) goto done;
            requests[0].menu = ids[0];
            for (i = 0; i < 3; ++i)
                if (requests[i].retired || !page_domain_menu_lookup(ids[i])) goto done;
        }
        if (mode == 1) {
            /* Required local parent outside the requested set blocks child. */
            if (mvdm_softpc_wow_page_domain_retire_menus(1, requests) ||
                    GetLastError() != ERROR_BUSY || requests[0].retired) goto done;
            /* Add a raw copied cycle; no membership event can hide it. */
            items = domain.guest_menu_items[LOWORD(ids[0])];
            mvdm_cpu_access_current()->store_dword(items + 12,
                domain.guest_menus[LOWORD(ids[2])] + domain.client_delta);
            if (mvdm_softpc_wow_page_domain_retire_menus(3, requests) || GetLastError() != ERROR_BUSY) goto done;
            for (i = 0; i < 3; ++i) {
                if (requests[i].retired) goto done;
                requests[i].optional = 1;
            }
            if (!mvdm_softpc_wow_page_domain_retire_menus(3, requests)) goto done;
            for (i = 0; i < 3; ++i) if (requests[i].retired) goto done;
            mvdm_cpu_access_current()->store_dword(items + 12, 0);
        }
        if (mode == 2) {
            if (!mvdm_softpc_wow_page_domain_retire_menus(1, requests) || !requests[0].retired ||
                    mvdm_cpu_access_current()->read_dword(domain.guest_menu_items[LOWORD(ids[1])] + 12)) goto done;
            if (!mvdm_softpc_wow_page_domain_retire_menus(2, requests + 1)) goto done;
            continue;
        }
        if (mode == 3) {
            /* Arrange an external source to retire before its target, so
             * clearing the later target must not write freed source storage. */
            for (i = 0; i < 3; ++i)
                mvdm_cpu_access_current()->store_dword(domain.guest_menu_items[LOWORD(ids[i])] + 12, 0);
            low = high = 0;
            for (i = 1; i < 3; ++i) {
                if (domain.guest_menus[LOWORD(ids[i])] < domain.guest_menus[LOWORD(ids[low])]) low = i;
                if (domain.guest_menus[LOWORD(ids[i])] > domain.guest_menus[LOWORD(ids[high])]) high = i;
            }
            mvdm_cpu_access_current()->store_dword(domain.guest_menu_items[LOWORD(ids[low])] + 12,
                domain.guest_menus[LOWORD(ids[high])] + domain.client_delta);
        }
        if (mode == 4) wow_fixture_fail_window_free(MAXDWORD);
        if (mode >= 5) {
            /* Nodes, queue, edge vector, then parent retirement pair. */
            menu_heap_calls = 0;
            menu_heap_fail_at = mode == 5 ? 1 : mode == 6 ? 4 : 6;
            if (mvdm_softpc_wow_page_domain_retire_menus(3, requests) ||
                    GetLastError() != ERROR_NOT_ENOUGH_MEMORY) goto done;
            menu_heap_fail_at = 0;
            if (mode == 7) {
                if (!requests[2].retired || requests[0].retired || requests[1].retired) goto done;
                if (!mvdm_softpc_wow_page_domain_retire_menus(2, requests)) goto done;
                continue;
            }
            for (i = 0; i < 3; ++i) if (requests[i].retired) goto done;
        }
        if (!mvdm_softpc_wow_page_domain_retire_menus(3, requests)) goto done;
        for (i = 0; i < 3; ++i)
            if (!requests[i].retired || domain.guest_menus[LOWORD(ids[i])]) goto done;
        if (mode == 4) {
            if (free_attempts != 6 || !retired_menu_storage) goto done;
            wow_fixture_fail_window_free(0);
            page_domain_collect_menu_storage();
            if (retired_menu_storage) goto done;
        }
    }
    ok = 1;
done:
    menu_heap_fail_at = 0; wow_fixture_fail_window_free(0);
    if (!ok) fprintf(stderr, "MENU_RETIRE_BATCH failure_mode=%lu error=%lu\n", mode, GetLastError());
    /* Remove test edges before cleaning an interrupted negative case. */
    for (i = 0; i < 3; ++i) if (domain.guest_menus[LOWORD(ids[i])])
        mvdm_cpu_access_current()->store_dword(domain.guest_menu_items[LOWORD(ids[i])] + 12, 0);
    for (i = 0; i < 3; ++i) if (domain.guest_menus[LOWORD(ids[i])])
        (void)mvdm_softpc_wow_page_domain_retire_menu(ids[i]);
    page_domain_collect_menu_storage();
    if (ok) fprintf(stderr, "MENU_RETIRE_BATCH chain=1 full_identity=1 duplicate_rejected=1 local_block=1 cycle=1 optional=1 external_clear=1 freed_source=1 allocation_failure=3 partial_prefix=1 decommit_retry=1\n");
    return ok;
}
