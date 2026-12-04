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
    DWORD error;
} filesystem_instance;
static filesystem_instance **instances;
static DWORD cpu_thread;

static void create_instance(void **source)
{
    filesystem_instance *from=(filesystem_instance *)*source,*to=*instances;
    to->context=NULL;
    to->error=from->error;
    if(!to->error)to->error=from->context?
        compat_guest_drives_clone_context(from->context,&to->context):ERROR_INVALID_STATE;
}
static void retire_instance(void)
{
    filesystem_instance *slot=*instances;
    compat_guest_drives_close(slot->context);
    slot->context=NULL;slot->error=ERROR_INVALID_STATE;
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
    if(!base)return ERROR_INVALID_PARAMETER;
    if(!compat_guest_drives_mask(base))return ERROR_SUCCESS;
    if(NIDDB_is_active())return ERROR_BUSY;
    cpu_thread=GetCurrentThreadId();
    instances=(filesystem_instance **)NIDDB_Allocate_Instance_Data(
        sizeof(filesystem_instance),create_instance,retire_instance);
    if(!instances){cpu_thread=0;return ERROR_NOT_ENOUGH_MEMORY;}
    (*instances)->context=base;(*instances)->error=ERROR_SUCCESS;
    compat_guest_fs_select_provider(select_instance,NULL);
    return ERROR_SUCCESS;
}
DWORD ntvdm_guest_fs_instances_end(void)
{
    if(!instances)return ERROR_SUCCESS;
    if(GetCurrentThreadId()!=cpu_thread)return ERROR_ACCESS_DENIED;
    /* Do not reset unrelated device owners or release live VM contexts. */
    if(NIDDB_is_active())return ERROR_BUSY;
    compat_guest_fs_select_provider(NULL,NULL);
    NIDDB_Deallocate_Instance_Data((void **)instances);
    instances=NULL;cpu_thread=0;
    return ERROR_SUCCESS;
}

DWORD ntvdm_guest_fs_instances_shutdown(void)
{
    if(!instances)return ERROR_SUCCESS;
    if(GetCurrentThreadId()!=cpu_thread)return ERROR_ACCESS_DENIED;
    /* Worker-final boundary only: all producers have stopped, guest memory
     * is still alive. Retire original mouse slots together with our clones. */
    if(NIDDB_is_active())NIDDB_System_Reboot();
    return ntvdm_guest_fs_instances_end();
}
