#include <stdio.h>
#include <stddef.h>
#include "wow32-dll/include/wow_task_parent.h"
#include "mvdm-host/inc/tdb16.h"
#include "compat/include/wow_callback_frame_lease.h"
#include "wow-callback-frame-address.h"

/* Native ABI fixture: real /Gz WOW binding, cdecl worker stand-ins. No guest
 * execution or real session/memory publication is claimed by this test. */
static unsigned address_calls, acquire_calls, release_calls, errors;
static uint8_t data[8];
static TDB tdb;
static BOOL reject_tdb_acquire, reject_tdb_release;

#define CHECK_PARENT(condition) do { if (!(condition)) { \
    fprintf(stderr, "WOW_TASK_PARENT_TDB_FAIL line=%u error=%lu\n", __LINE__, GetLastError()); \
    return 4; } } while (0)

/* Only the remaining resource lease ABI is tested. CallBack16 no longer
 * consumes this helper or a current-CPU-mode address conversion. */
int __cdecl mvdm_softpc_protected_address(uint16_t selector, uint32_t offset,
    uint32_t *address_out)
{
    ++address_calls;
    if (selector != 0x1234u) return 0;
    *address_out = 0x1000u + offset;
    return 1;
}

int __cdecl mvdm_softpc_guest_memory_acquire(uint32_t address, uint32_t count,
    uint32_t access, guest_memory_lease **lease_out, uint8_t **bytes_out)
{
    ++acquire_calls;
    if (address == 0x1000u) {
        if (access != GUEST_MEMORY_ACCESS_READ || count != offsetof(TDB, TDB_sig) + sizeof(WORD)) {
            ++errors;
            return 0;
        }
        if (reject_tdb_acquire) return 0;
        *lease_out = (guest_memory_lease *)&tdb;
        *bytes_out = (uint8_t *)&tdb;
        return 1;
    }
    if (address != 0x1020u || access != GUEST_MEMORY_ACCESS_WRITE) ++errors;
    if (count > sizeof(data)) return 0;
    *lease_out = (guest_memory_lease *)data;
    *bytes_out = data;
    return 1;
}

int __cdecl mvdm_softpc_guest_memory_release(guest_memory_lease *lease, int commit)
{
    ++release_calls;
    if (lease == (guest_memory_lease *)&tdb) {
        if (commit) ++errors;
        return !reject_tdb_release;
    }
    if (lease != (guest_memory_lease *)data || commit != 1) ++errors;
    return 1;
}

static int verify_task_parent(void)
{
    WORD parent = 99;
    address_calls = acquire_calls = release_calls = 0;
    tdb.TDB_sig = TDB_SIGNATURE;
    tdb.TDB_Parent = 0x4321;
    CHECK_PARENT(wow_task_parent(0x1234, &parent) && parent == 0x4321);
    CHECK_PARENT(address_calls == 1 && acquire_calls == 1 && release_calls == 1);
    tdb.TDB_Parent = 0;
    CHECK_PARENT(wow_task_parent(0x1234, &parent) && parent == 0);
    parent = 99;
    CHECK_PARENT(!wow_task_parent(0, &parent) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK_PARENT(!wow_task_parent(0x11234, &parent) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK_PARENT(!wow_task_parent(0x1234, NULL) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK_PARENT(parent == 99 && address_calls == 2 && acquire_calls == 2 && release_calls == 2);
    tdb.TDB_sig = 0;
    CHECK_PARENT(!wow_task_parent(0x1234, &parent) && parent == 0 && GetLastError() == ERROR_INVALID_DATA);
    tdb.TDB_sig = TDB_SIGNATURE;
    tdb.TDB_Parent = 0x1234;
    CHECK_PARENT(!wow_task_parent(0x1234, &parent) && parent == 0 && GetLastError() == ERROR_INVALID_DATA);
    reject_tdb_acquire = TRUE;
    CHECK_PARENT(!wow_task_parent(0x1234, &parent) && parent == 0 && GetLastError() == ERROR_INVALID_ADDRESS);
    CHECK_PARENT(address_calls == 5 && acquire_calls == 5 && release_calls == 4);
    reject_tdb_acquire = FALSE;
    reject_tdb_release = TRUE;
    tdb.TDB_Parent = 0x4321;
    CHECK_PARENT(!wow_task_parent(0x1234, &parent) && parent == 0 && GetLastError() == ERROR_INVALID_ADDRESS);
    CHECK_PARENT(!errors && address_calls == 6 && acquire_calls == 6 && release_calls == 5);
    puts("WOW_TASK_PARENT_TDB_OK acquire=6 release=5");
    return 0;
}

int __cdecl main(void)
{
    wow_callback_frame_lease view;
    unsigned before, after;
    int good, released, bad_selector, failed_acquire;
    __asm mov before, esp
    good = wow_callback_frame_acquire_protected_vp(0x12340020u, 8,
        GUEST_MEMORY_ACCESS_WRITE, &view);
    if (!good || view.bytes != data || view.guest_address != 0x1020u ||
        view.byte_count != 8) ++errors;
    released = wow_callback_frame_release(&view, 1);
    if (view.lease || view.bytes || view.byte_count) ++errors;
    bad_selector = wow_callback_frame_acquire_protected_vp(0x43210020u, 8,
        GUEST_MEMORY_ACCESS_WRITE, &view);
    failed_acquire = wow_callback_frame_acquire_protected_vp(0x12340020u, 9,
        GUEST_MEMORY_ACCESS_WRITE, &view);
    __asm mov after, esp
    __asm mov esp, before
    printf("stack_delta=%d address=%u acquire=%u release=%u errors=%u\n",
        (int)(after - before), address_calls, acquire_calls, release_calls, errors);
    if (before != after || !good || !released || bad_selector || failed_acquire ||
        errors || address_calls != 3 || acquire_calls != 2 || release_calls != 1)
        return 3;
    puts("WOW_STDCALL_TO_CDECL_WORKER_LEASE_ABI_OK");
    return verify_task_parent();
}
