#include "guest_fs_instances.h"
#include "compat/include/guest_fs.h"

/* Existing selected x86 NIDDB ABI. The manager owns these slot blocks and
 * activates the destination before callbacks; it never owns the nested map. */
extern void **NIDDB_Allocate_Instance_Data(int,void (*)(void **),void (*)(void));
extern void NIDDB_Deallocate_Instance_Data(void **);
extern void virtual_swap_instance(void);
extern int NIDDB_is_active(void);
extern void NIDDB_System_Reboot(void);
typedef struct filesystem_instance {
    compat_guest_drives *context;
    compat_drive_environment drives;
    DWORD error;
} filesystem_instance;
static filesystem_instance **instances;
static DWORD cpu_thread;

static void create_instance(void **source)
{
    filesystem_instance *from=(filesystem_instance *)*source,*to=*instances;
    to->context=NULL;
    to->error=from->error;
    /* NIDDB copies the pre-Windows snapshot, never another live VM.
     * Outside virtualization no drive overrides are written to that snapshot. */
    if(!to->error && from->context)
        to->error=compat_guest_drives_clone_context(from->context,&to->context);
}
static void retire_instance(void)
{
    filesystem_instance *slot=*instances;
    unsigned i;
    for(i=0;i<26;++i)
        if(slot->drives.value[i])HeapFree(GetProcessHeap(),0,slot->drives.value[i]);
    compat_guest_drives_close(slot->context);
    slot->context=NULL;slot->error=ERROR_INVALID_STATE;
}
static compat_drive_environment *select_drives(void)
{
    if(GetCurrentThreadId()!=cpu_thread || !NIDDB_is_active())return NULL;
    virtual_swap_instance();
    return &(*instances)->drives;
}
static DWORD select_instance(void *argument,compat_guest_drives **output)
{
    filesystem_instance *slot;
    (void)argument;*output=NULL;
    /* Reject before touching CPU mappings or NIDDB's borrowed master pointer. */
    if(GetCurrentThreadId()!=cpu_thread)return ERROR_ACCESS_DENIED;
    if(!instances)return ERROR_INVALID_STATE;
    virtual_swap_instance();
    slot=*instances;
    if(!slot)return ERROR_INVALID_STATE;
    if(slot->error)return slot->error;
    if(!slot->context)return ERROR_INVALID_STATE;
    *output=slot->context;
    return ERROR_SUCCESS;
}
DWORD ntvdm_guest_fs_instances_begin(compat_guest_drives *base)
{
    if(instances)return ERROR_ALREADY_INITIALIZED;
    if(NIDDB_is_active())return ERROR_BUSY;
    cpu_thread=GetCurrentThreadId();
    instances=(filesystem_instance **)NIDDB_Allocate_Instance_Data(
        sizeof(filesystem_instance),create_instance,retire_instance);
    if(!instances){cpu_thread=0;return ERROR_NOT_ENOUGH_MEMORY;}
    ZeroMemory(*instances,sizeof(filesystem_instance));
    compat_guest_fs_drive_provider(select_drives);
    if(base && compat_guest_drives_mask(base)){
        (*instances)->context=base;
        compat_guest_fs_select_provider(select_instance,NULL);
    }
    return ERROR_SUCCESS;
}
DWORD ntvdm_guest_fs_instances_end(ntvdm_fs_retirement mode)
{
    if(!instances)return ERROR_SUCCESS;
    if(GetCurrentThreadId()!=cpu_thread)return ERROR_ACCESS_DENIED;
    if(NIDDB_is_active()) {
        if(mode!=NTVDM_FS_WORKER_FINAL)return ERROR_BUSY;
        NIDDB_System_Reboot();
        if(NIDDB_is_active())return ERROR_BUSY;
    }
    compat_guest_fs_drive_provider(NULL);
    compat_guest_fs_select_provider(NULL,NULL);
    NIDDB_Deallocate_Instance_Data((void **)instances);
    instances=NULL;cpu_thread=0;
    return ERROR_SUCCESS;
}
