#include "guest_fs_instances.h"
#include "compat/include/guest_fs.h"

extern void **NIDDB_Allocate_Instance_Data(int, void (*)(void **), void (*)(void));
extern void NIDDB_Deallocate_Instance_Data(void **);
extern int NIDDB_is_active(void);
extern void virtual_swap_instance(void), NIDDB_System_Reboot(void);

typedef struct {
    compat_guest_fs_drive_environment cwd;
    compat_guest_fs_drives *map;
    DWORD status;
} ntvdm_exe_drive_view;
static ntvdm_exe_drive_view **ntvdm_exe_current;
static DWORD ntvdm_exe_cpu;

/* NIDDB selects the destination before calling us. Only the root map is borrowed. */
static void ntvdm_exe_inherit(void **snapshot)
{
    ntvdm_exe_drive_view *root = *snapshot, *child = *ntvdm_exe_current;
    ZeroMemory(child, sizeof(*child));
    if (root->map) child->status = compat_guest_fs_drives_clone_context(root->map, &child->map);
}

static void ntvdm_exe_release_view(void)
{
    ntvdm_exe_drive_view *v = *ntvdm_exe_current;
    for (unsigned d = 0; d < ARRAYSIZE(v->cwd.value); d++)
        if (v->cwd.value[d]) HeapFree(GetProcessHeap(), 0, v->cwd.value[d]);
    compat_guest_fs_drives_close(v->map);
    v->map = NULL;
    v->status = ERROR_INVALID_STATE;
}

static compat_guest_fs_drive_environment *ntvdm_exe_directories(void)
{
    if (ntvdm_exe_cpu != GetCurrentThreadId() || !NIDDB_is_active()) return NULL;
    virtual_swap_instance();
    return &(*ntvdm_exe_current)->cwd;
}

static DWORD ntvdm_exe_mapping(void *unused, compat_guest_fs_drives **map)
{
    (void)unused;
    *map = NULL;
    if (ntvdm_exe_cpu != GetCurrentThreadId()) return ERROR_ACCESS_DENIED;
    virtual_swap_instance();
    ntvdm_exe_drive_view *v = *ntvdm_exe_current;
    if (v && v->status) return v->status;
    if (!v || !v->map) return ERROR_INVALID_STATE;
    *map = v->map;
    return 0;
}

DWORD ntvdm_exe_guest_fs_instances_begin(compat_guest_fs_drives *base)
{
    if (ntvdm_exe_current) return ERROR_ALREADY_INITIALIZED;
    if (NIDDB_is_active()) return ERROR_BUSY;
    ntvdm_exe_current = (ntvdm_exe_drive_view **)NIDDB_Allocate_Instance_Data(sizeof(ntvdm_exe_drive_view), ntvdm_exe_inherit, ntvdm_exe_release_view);
    if (!ntvdm_exe_current) return ERROR_NOT_ENOUGH_MEMORY;
    ntvdm_exe_cpu = GetCurrentThreadId();
    ZeroMemory(*ntvdm_exe_current, sizeof(**ntvdm_exe_current));
    if (base && compat_guest_fs_drives_mask(base)) {
        (*ntvdm_exe_current)->map = base;
        compat_guest_fs_select_provider(ntvdm_exe_mapping, NULL);
    }
    compat_guest_fs_drive_provider(ntvdm_exe_directories);
    return 0;
}

DWORD ntvdm_exe_guest_fs_instances_end(ntvdm_exe_fs_retirement reason)
{
    if (!ntvdm_exe_current) return 0;
    if (ntvdm_exe_cpu != GetCurrentThreadId()) return ERROR_ACCESS_DENIED;
    if (reason == NTVDM_EXE_FS_WORKER_FINAL && NIDDB_is_active()) NIDDB_System_Reboot();
    if (NIDDB_is_active()) return ERROR_BUSY;
    compat_guest_fs_select_provider(NULL, NULL);
    compat_guest_fs_drive_provider(NULL);
    NIDDB_Deallocate_Instance_Data((void **)ntvdm_exe_current);
    ntvdm_exe_current = NULL;
    ntvdm_exe_cpu = 0;
    return 0;
}
