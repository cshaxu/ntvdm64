#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "compat/include/guest_fs.h"
#include "ntvdm-exe/softpc/guest_fs_instances.h"

#define NTVDM_EXE_TEST_CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%d: %s\n", __LINE__, #condition); exit(1); \
} } while (0)

struct compat_guest_fs_drives { DWORD mask; };
static compat_guest_fs_drives ntvdm_exe_test_base = {4}, ntvdm_exe_test_clone, ntvdm_exe_test_unmapped;
static compat_guest_fs_select_fn ntvdm_exe_test_select_context;
static compat_guest_fs_environment_fn ntvdm_exe_test_select_drive;
void compat_guest_fs_drive_provider(compat_guest_fs_environment_fn selector)
{
    ntvdm_exe_test_select_drive = selector;
}
static void *ntvdm_exe_test_select_argument;
static void (*ntvdm_exe_test_create_slot)(void **);
static void (*ntvdm_exe_test_retire_slot)(void);
static void *ntvdm_exe_test_current_slot, *ntvdm_exe_test_base_slot, *ntvdm_exe_test_child_slot;
static SIZE_T ntvdm_exe_test_slot_bytes;
static unsigned ntvdm_exe_test_swaps, ntvdm_exe_test_closes, ntvdm_exe_test_reboots;
static BOOL ntvdm_exe_test_active, ntvdm_exe_test_select_child, ntvdm_exe_test_fail_registration, ntvdm_exe_test_fail_clone, ntvdm_exe_test_refuse_reboot;

DWORD compat_guest_fs_drives_mask(const compat_guest_fs_drives *context)
{
    return context->mask;
}

DWORD compat_guest_fs_drives_clone_context(const compat_guest_fs_drives *source, compat_guest_fs_drives **result)
{
    NTVDM_EXE_TEST_CHECK(source == &ntvdm_exe_test_base && *result == NULL);
    if (ntvdm_exe_test_fail_clone) return ERROR_NOT_ENOUGH_MEMORY;
    *result = &ntvdm_exe_test_clone;
    return ERROR_SUCCESS;
}

void compat_guest_fs_drives_close(compat_guest_fs_drives *context)
{
    if (context) {
        NTVDM_EXE_TEST_CHECK(context == &ntvdm_exe_test_clone);
        ++ntvdm_exe_test_closes;
    }
}

void compat_guest_fs_select_provider(compat_guest_fs_select_fn provider, void *argument)
{
    ntvdm_exe_test_select_context = provider;
    ntvdm_exe_test_select_argument = argument;
}

void **NIDDB_Allocate_Instance_Data(int bytes, void (*create)(void **), void (*retire)(void))
{
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_active && !ntvdm_exe_test_base_slot && bytes > 0 && create && retire);
    if (ntvdm_exe_test_fail_registration) return NULL;
    ntvdm_exe_test_slot_bytes = (SIZE_T)bytes;
    ntvdm_exe_test_base_slot = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, ntvdm_exe_test_slot_bytes);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_base_slot);
    ntvdm_exe_test_current_slot = ntvdm_exe_test_base_slot;
    ntvdm_exe_test_create_slot = create;
    ntvdm_exe_test_retire_slot = retire;
    return &ntvdm_exe_test_current_slot;
}

void NIDDB_Deallocate_Instance_Data(void **slot)
{
    NTVDM_EXE_TEST_CHECK(slot == &ntvdm_exe_test_current_slot && ntvdm_exe_test_current_slot == ntvdm_exe_test_base_slot && !ntvdm_exe_test_active);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_select_context == NULL && !ntvdm_exe_test_child_slot);
    NTVDM_EXE_TEST_CHECK(HeapFree(GetProcessHeap(), 0, ntvdm_exe_test_base_slot));
    ntvdm_exe_test_base_slot = ntvdm_exe_test_current_slot = NULL;
}

void virtual_swap_instance(void)
{
    ++ntvdm_exe_test_swaps;
    ntvdm_exe_test_current_slot = ntvdm_exe_test_select_child ? ntvdm_exe_test_child_slot : ntvdm_exe_test_base_slot;
}

int NIDDB_is_active(void)
{
    return ntvdm_exe_test_active;
}

static void ntvdm_exe_test_add_child(void)
{
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_child_slot);
    ntvdm_exe_test_child_slot = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, ntvdm_exe_test_slot_bytes);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_child_slot);
    ntvdm_exe_test_active = ntvdm_exe_test_select_child = TRUE;
    ntvdm_exe_test_current_slot = ntvdm_exe_test_child_slot;
    ntvdm_exe_test_create_slot(&ntvdm_exe_test_base_slot);
}

void NIDDB_System_Reboot(void)
{
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_active && ntvdm_exe_test_child_slot);
    if (ntvdm_exe_test_refuse_reboot) return;
    ++ntvdm_exe_test_reboots;
    ntvdm_exe_test_current_slot = ntvdm_exe_test_child_slot;
    ntvdm_exe_test_retire_slot();
    NTVDM_EXE_TEST_CHECK(HeapFree(GetProcessHeap(), 0, ntvdm_exe_test_child_slot));
    ntvdm_exe_test_child_slot = NULL;
    ntvdm_exe_test_active = ntvdm_exe_test_select_child = FALSE;
    ntvdm_exe_test_current_slot = ntvdm_exe_test_base_slot;
}

static DWORD WINAPI ntvdm_exe_test_foreign_thread(void *unused)
{
    compat_guest_fs_drives *selected = &ntvdm_exe_test_base;
    unsigned before = ntvdm_exe_test_swaps;
    (void)unused;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_select_context(ntvdm_exe_test_select_argument, &selected) == ERROR_ACCESS_DENIED && !selected);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_IDLE_ONLY) == ERROR_ACCESS_DENIED);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_WORKER_FINAL) == ERROR_ACCESS_DENIED);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_swaps == before && ntvdm_exe_test_reboots == 0);
    return 0;
}

int main(void)
{
    compat_guest_fs_drives *selected = NULL;
    HANDLE worker;
    DWORD exit_code;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_begin(NULL) && !ntvdm_exe_test_select_context && ntvdm_exe_test_select_drive && !ntvdm_exe_test_select_drive());
    ntvdm_exe_test_add_child();
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_select_drive() && !ntvdm_exe_test_select_drive()->value[14]);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_WORKER_FINAL) && !ntvdm_exe_test_select_drive && !ntvdm_exe_test_closes);
    ntvdm_exe_test_reboots = 0;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_begin(&ntvdm_exe_test_unmapped) && !ntvdm_exe_test_select_context);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_IDLE_ONLY) && !ntvdm_exe_test_select_drive);
    ntvdm_exe_test_active = TRUE;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_guest_fs_instances_begin(&ntvdm_exe_test_base) == ERROR_BUSY && !ntvdm_exe_test_select_context);
    ntvdm_exe_test_active = FALSE;
    ntvdm_exe_test_fail_registration = TRUE;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_guest_fs_instances_begin(&ntvdm_exe_test_base) == ERROR_NOT_ENOUGH_MEMORY && !ntvdm_exe_test_select_context);
    ntvdm_exe_test_fail_registration = FALSE;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_begin(&ntvdm_exe_test_base) && ntvdm_exe_test_select_context);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_guest_fs_instances_begin(&ntvdm_exe_test_base) == ERROR_ALREADY_INITIALIZED);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_select_context(ntvdm_exe_test_select_argument, &selected) && selected == &ntvdm_exe_test_base);
    worker = CreateThread(NULL, 0, ntvdm_exe_test_foreign_thread, NULL, 0, NULL);
    NTVDM_EXE_TEST_CHECK(worker && WaitForSingleObject(worker, 5000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(GetExitCodeThread(worker, &exit_code) && exit_code == 0);
    NTVDM_EXE_TEST_CHECK(CloseHandle(worker));

    ntvdm_exe_test_fail_clone = TRUE;
    ntvdm_exe_test_add_child();
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_IDLE_ONLY) == ERROR_BUSY);
    ntvdm_exe_test_refuse_reboot = TRUE;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_WORKER_FINAL) == ERROR_BUSY && ntvdm_exe_test_select_context && ntvdm_exe_test_child_slot);
    ntvdm_exe_test_refuse_reboot = FALSE;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_select_context(ntvdm_exe_test_select_argument, &selected) == ERROR_NOT_ENOUGH_MEMORY && !selected);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_WORKER_FINAL) && ntvdm_exe_test_reboots == 1 && ntvdm_exe_test_closes == 0 && !ntvdm_exe_test_select_context);

    ntvdm_exe_test_fail_clone = FALSE;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_begin(&ntvdm_exe_test_base));
    ntvdm_exe_test_add_child();
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_select_context(ntvdm_exe_test_select_argument, &selected) && selected == &ntvdm_exe_test_clone);
    ntvdm_exe_test_select_child = FALSE;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_select_context(ntvdm_exe_test_select_argument, &selected) && selected == &ntvdm_exe_test_base);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_WORKER_FINAL) && ntvdm_exe_test_reboots == 2 && ntvdm_exe_test_closes == 1 && !ntvdm_exe_test_select_context);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_IDLE_ONLY) && !ntvdm_exe_test_base_slot);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_begin(&ntvdm_exe_test_base));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_IDLE_ONLY) && !ntvdm_exe_test_base_slot && !ntvdm_exe_test_select_context && ntvdm_exe_test_reboots == 2);
    return 0;
}
