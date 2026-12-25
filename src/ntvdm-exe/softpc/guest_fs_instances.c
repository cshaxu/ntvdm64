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
} drive_view;
static drive_view **current;
static DWORD cpu;

/* NIDDB selects the destination before calling us. Only the root map is borrowed. */
static void inherit(void **snapshot)
{
    drive_view *root = *snapshot, *child = *current;
    ZeroMemory(child, sizeof(*child));
    if (root->map) child->status = compat_guest_fs_drives_clone_context(root->map, &child->map);
}

static void release_view(void)
{
    drive_view *v = *current;
    for (unsigned d = 0; d < ARRAYSIZE(v->cwd.value); d++)
        if (v->cwd.value[d]) HeapFree(GetProcessHeap(), 0, v->cwd.value[d]);
    compat_guest_fs_drives_close(v->map);
    v->map = NULL;
    v->status = ERROR_INVALID_STATE;
}

static compat_guest_fs_drive_environment *directories(void)
{
    if (cpu != GetCurrentThreadId() || !NIDDB_is_active()) return NULL;
    virtual_swap_instance();
    return &(*current)->cwd;
}

static DWORD mapping(void *unused, compat_guest_fs_drives **map)
{
    (void)unused;
    *map = NULL;
    if (cpu != GetCurrentThreadId()) return ERROR_ACCESS_DENIED;
    virtual_swap_instance();
    drive_view *v = *current;
    if (v && v->status) return v->status;
    if (!v || !v->map) return ERROR_INVALID_STATE;
    *map = v->map;
    return 0;
}

DWORD ntvdm_guest_fs_instances_begin(compat_guest_fs_drives *base)
{
    if (current) return ERROR_ALREADY_INITIALIZED;
    if (NIDDB_is_active()) return ERROR_BUSY;
    current = (drive_view **)NIDDB_Allocate_Instance_Data(sizeof(drive_view), inherit, release_view);
    if (!current) return ERROR_NOT_ENOUGH_MEMORY;
    cpu = GetCurrentThreadId();
    ZeroMemory(*current, sizeof(**current));
    if (base && compat_guest_fs_drives_mask(base)) {
        (*current)->map = base;
        compat_guest_fs_select_provider(mapping, NULL);
    }
    compat_guest_fs_drive_provider(directories);
    return 0;
}

DWORD ntvdm_guest_fs_instances_end(ntvdm_fs_retirement reason)
{
    if (!current) return 0;
    if (cpu != GetCurrentThreadId()) return ERROR_ACCESS_DENIED;
    if (reason == NTVDM_FS_WORKER_FINAL && NIDDB_is_active()) NIDDB_System_Reboot();
    if (NIDDB_is_active()) return ERROR_BUSY;
    compat_guest_fs_select_provider(NULL, NULL);
    compat_guest_fs_drive_provider(NULL);
    NIDDB_Deallocate_Instance_Data((void **)current);
    current = NULL;
    cpu = 0;
    return 0;
}
