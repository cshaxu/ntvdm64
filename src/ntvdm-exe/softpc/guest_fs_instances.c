#include "guest_fs_instances.h"
#include "compat/include/guest_fs.h"

extern void **NIDDB_Allocate_Instance_Data(int, void (*)(void **), void (*)(void));
extern void NIDDB_Deallocate_Instance_Data(void **);
extern int NIDDB_is_active(void);
extern void virtual_swap_instance(void), NIDDB_System_Reboot(void);

static compat_guest_fs_drive_environment **ntvdm_exe_current;
static DWORD ntvdm_exe_cpu;

static void ntvdm_exe_init_directories(void **snapshot)
{
    /* A child must not inherit pointers owned by the source VM. */
    (void)snapshot;
    ZeroMemory(*ntvdm_exe_current, sizeof(**ntvdm_exe_current));
}

static void ntvdm_exe_release_view(void)
{
    compat_guest_fs_drive_environment *v = *ntvdm_exe_current;
    for (unsigned d = 0; d < ARRAYSIZE(v->value); d++)
        if (v->value[d]) HeapFree(GetProcessHeap(), 0, v->value[d]);
}

static compat_guest_fs_drive_environment *ntvdm_exe_directories(void)
{
    if (ntvdm_exe_cpu != GetCurrentThreadId() || !NIDDB_is_active()) return NULL;
    virtual_swap_instance();
    return *ntvdm_exe_current;
}

DWORD ntvdm_exe_guest_fs_instances_begin(void)
{
    if (ntvdm_exe_current) return ERROR_ALREADY_INITIALIZED;
    if (NIDDB_is_active()) return ERROR_BUSY;
    ntvdm_exe_current = (compat_guest_fs_drive_environment **)NIDDB_Allocate_Instance_Data(
        sizeof(**ntvdm_exe_current), ntvdm_exe_init_directories, ntvdm_exe_release_view);
    if (!ntvdm_exe_current) return ERROR_NOT_ENOUGH_MEMORY;
    ntvdm_exe_cpu = GetCurrentThreadId();
    ntvdm_exe_init_directories(NULL);
    compat_guest_fs_drive_provider(ntvdm_exe_directories);
    return 0;
}

DWORD ntvdm_exe_guest_fs_instances_end(ntvdm_exe_fs_retirement reason)
{
    if (!ntvdm_exe_current) return 0;
    if (ntvdm_exe_cpu != GetCurrentThreadId()) return ERROR_ACCESS_DENIED;
    if (reason == NTVDM_EXE_FS_WORKER_FINAL && NIDDB_is_active()) NIDDB_System_Reboot();
    if (NIDDB_is_active()) return ERROR_BUSY;
    compat_guest_fs_drive_provider(NULL);
    NIDDB_Deallocate_Instance_Data((void **)ntvdm_exe_current);
    ntvdm_exe_current = NULL;
    ntvdm_exe_cpu = 0;
    return 0;
}
