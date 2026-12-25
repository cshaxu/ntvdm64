#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "compat/include/guest_fs.h"
#include "ntvdm-exe/softpc/guest_fs_instances.h"

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%d: %s\n", __LINE__, #condition); exit(1); \
} } while (0)

struct compat_guest_fs_drives { DWORD mask; };
static compat_guest_fs_drives base = {4}, clone, unmapped;
static compat_guest_fs_select_fn select_context;
static compat_guest_fs_environment_fn select_drive;
void compat_guest_fs_drive_provider(compat_guest_fs_environment_fn selector)
{
    select_drive = selector;
}
static void *select_argument;
static void (*create_slot)(void **);
static void (*retire_slot)(void);
static void *current_slot, *base_slot, *child_slot;
static SIZE_T slot_bytes;
static unsigned swaps, closes, reboots;
static BOOL active, select_child, fail_registration, fail_clone, refuse_reboot;

DWORD compat_guest_fs_drives_mask(const compat_guest_fs_drives *context)
{
    return context->mask;
}

DWORD compat_guest_fs_drives_clone_context(const compat_guest_fs_drives *source, compat_guest_fs_drives **result)
{
    CHECK(source == &base && *result == NULL);
    if (fail_clone) return ERROR_NOT_ENOUGH_MEMORY;
    *result = &clone;
    return ERROR_SUCCESS;
}

void compat_guest_fs_drives_close(compat_guest_fs_drives *context)
{
    if (context) {
        CHECK(context == &clone);
        ++closes;
    }
}

void compat_guest_fs_select_provider(compat_guest_fs_select_fn provider, void *argument)
{
    select_context = provider;
    select_argument = argument;
}

void **NIDDB_Allocate_Instance_Data(int bytes, void (*create)(void **), void (*retire)(void))
{
    CHECK(!active && !base_slot && bytes > 0 && create && retire);
    if (fail_registration) return NULL;
    slot_bytes = (SIZE_T)bytes;
    base_slot = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, slot_bytes);
    CHECK(base_slot);
    current_slot = base_slot;
    create_slot = create;
    retire_slot = retire;
    return &current_slot;
}

void NIDDB_Deallocate_Instance_Data(void **slot)
{
    CHECK(slot == &current_slot && current_slot == base_slot && !active);
    CHECK(select_context == NULL && !child_slot);
    CHECK(HeapFree(GetProcessHeap(), 0, base_slot));
    base_slot = current_slot = NULL;
}

void virtual_swap_instance(void)
{
    ++swaps;
    current_slot = select_child ? child_slot : base_slot;
}

int NIDDB_is_active(void)
{
    return active;
}

static void add_child(void)
{
    CHECK(!child_slot);
    child_slot = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, slot_bytes);
    CHECK(child_slot);
    active = select_child = TRUE;
    current_slot = child_slot;
    create_slot(&base_slot);
}

void NIDDB_System_Reboot(void)
{
    CHECK(active && child_slot);
    if (refuse_reboot) return;
    ++reboots;
    current_slot = child_slot;
    retire_slot();
    CHECK(HeapFree(GetProcessHeap(), 0, child_slot));
    child_slot = NULL;
    active = select_child = FALSE;
    current_slot = base_slot;
}

static DWORD WINAPI foreign_thread(void *unused)
{
    compat_guest_fs_drives *selected = &base;
    unsigned before = swaps;
    (void)unused;
    CHECK(select_context(select_argument, &selected) == ERROR_ACCESS_DENIED && !selected);
    CHECK(ntvdm_guest_fs_instances_end(NTVDM_FS_IDLE_ONLY) == ERROR_ACCESS_DENIED);
    CHECK(ntvdm_guest_fs_instances_end(NTVDM_FS_WORKER_FINAL) == ERROR_ACCESS_DENIED);
    CHECK(swaps == before && reboots == 0);
    return 0;
}

int main(void)
{
    compat_guest_fs_drives *selected = NULL;
    HANDLE worker;
    DWORD exit_code;
    CHECK(!ntvdm_guest_fs_instances_begin(NULL) && !select_context && select_drive && !select_drive());
    add_child();
    CHECK(select_drive() && !select_drive()->value[14]);
    CHECK(!ntvdm_guest_fs_instances_end(NTVDM_FS_WORKER_FINAL) && !select_drive && !closes);
    reboots = 0;
    CHECK(!ntvdm_guest_fs_instances_begin(&unmapped) && !select_context);
    CHECK(!ntvdm_guest_fs_instances_end(NTVDM_FS_IDLE_ONLY) && !select_drive);
    active = TRUE;
    CHECK(ntvdm_guest_fs_instances_begin(&base) == ERROR_BUSY && !select_context);
    active = FALSE;
    fail_registration = TRUE;
    CHECK(ntvdm_guest_fs_instances_begin(&base) == ERROR_NOT_ENOUGH_MEMORY && !select_context);
    fail_registration = FALSE;
    CHECK(!ntvdm_guest_fs_instances_begin(&base) && select_context);
    CHECK(ntvdm_guest_fs_instances_begin(&base) == ERROR_ALREADY_INITIALIZED);
    CHECK(!select_context(select_argument, &selected) && selected == &base);
    worker = CreateThread(NULL, 0, foreign_thread, NULL, 0, NULL);
    CHECK(worker && WaitForSingleObject(worker, 5000) == WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(worker, &exit_code) && exit_code == 0);
    CHECK(CloseHandle(worker));

    fail_clone = TRUE;
    add_child();
    CHECK(ntvdm_guest_fs_instances_end(NTVDM_FS_IDLE_ONLY) == ERROR_BUSY);
    refuse_reboot = TRUE;
    CHECK(ntvdm_guest_fs_instances_end(NTVDM_FS_WORKER_FINAL) == ERROR_BUSY && select_context && child_slot);
    refuse_reboot = FALSE;
    CHECK(select_context(select_argument, &selected) == ERROR_NOT_ENOUGH_MEMORY && !selected);
    CHECK(!ntvdm_guest_fs_instances_end(NTVDM_FS_WORKER_FINAL) && reboots == 1 && closes == 0 && !select_context);

    fail_clone = FALSE;
    CHECK(!ntvdm_guest_fs_instances_begin(&base));
    add_child();
    CHECK(!select_context(select_argument, &selected) && selected == &clone);
    select_child = FALSE;
    CHECK(!select_context(select_argument, &selected) && selected == &base);
    CHECK(!ntvdm_guest_fs_instances_end(NTVDM_FS_WORKER_FINAL) && reboots == 2 && closes == 1 && !select_context);
    CHECK(!ntvdm_guest_fs_instances_end(NTVDM_FS_IDLE_ONLY) && !base_slot);
    CHECK(!ntvdm_guest_fs_instances_begin(&base));
    CHECK(!ntvdm_guest_fs_instances_end(NTVDM_FS_IDLE_ONLY) && !base_slot && !select_context && reboots == 2);
    return 0;
}
