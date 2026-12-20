#include <windows.h>
#include <winternl.h>
#include "wow_menu_client_bindings.h"
#include "wow_cleanup_bindings.h"

/* _WOWCleanup reads hTaskWow through the first member. Only allocation
 * creates an owner. USER32 owns menu contents, links and borrowed menus. */
typedef struct wow_menu_client_object {
    DWORD hTaskWow;
    HMENU native;
} wow_menu_client_object;

HMENU WINAPI wow_menu_client_full_handle(wow_user_object_table *table, HMENU menu)
{
    ULONG value = (ULONG)(ULONG_PTR)menu;
    WORD index = LOWORD(value);
    wow_cleanup_handle *entry;
    wow_menu_client_object *object;
    if (!table || !index || index == 1u || index == 0xffffu) return NULL;
    entry = &table->entries[index];
    if (entry->bType != wow_cleanup_provider_current()->menu_type || !(object = entry->phead)) return NULL;
    if (value != (ULONG)(ULONG_PTR)object->native &&
            value != (ULONG)(LONG)(SHORT)index && value != (ULONG)index)
        return NULL;
    return object->native;
}

static void forget_menu(wow_cleanup_handle *entry)
{
    HeapFree(GetProcessHeap(), 0, entry->phead);
    ZeroMemory(entry, sizeof(*entry));
}

BOOL WINAPI wow_menu_client_register_created(wow_task_order_process *process,
    DWORD task, HMENU menu)
{
    WORD slot = LOWORD(menu);
    wow_cleanup_handle *entry;
    wow_menu_client_object *object;
    if (!process || !process->objects || !task) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (slot <= 1 || slot == 0xffffu || !IsMenu(menu)) {
        SetLastError(ERROR_INVALID_MENU_HANDLE); return FALSE;
    }
    entry = &process->objects->entries[slot];
    if (entry->bType == wow_cleanup_provider_current()->menu_type &&
            entry->pOwner == process && !IsMenu(((wow_menu_client_object *)entry->phead)->native))
        forget_menu(entry);
    if (entry->bType != wow_cleanup_provider_current()->free_type) {
        SetLastError(ERROR_ALREADY_EXISTS); return FALSE;
    }
    object = HeapAlloc(GetProcessHeap(), 0, sizeof(*object));
    if (!object) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE; }
    object->hTaskWow = task;
    object->native = menu;
    entry->phead = object;
    entry->pOwner = process;
    entry->wUniq = HIWORD(menu);
    entry->bType = wow_cleanup_provider_current()->menu_type;
    if (slot > process->objects->last_handle) process->objects->last_handle = slot;
    return TRUE;
}

/* Native deletion can invalidate an entire subtree. RemoveMenu instead
 * detaches a still-live submenu. Test the full identity in either case. */
BOOL WINAPI wow_menu_client_retire_destroyed(wow_task_order_process *process)
{
    ULONG i;
    BYTE type = wow_cleanup_provider_current()->menu_type;
    if (!process || !process->objects) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    for (i = 0; i <= process->objects->last_handle; ++i) {
        wow_cleanup_handle *entry = &process->objects->entries[i];
        if (entry->bType == type && entry->pOwner == process &&
                !IsMenu(((wow_menu_client_object *)entry->phead)->native))
            forget_menu(entry);
    }
    return TRUE;
}

BOOL WINAPI wow_menu_client_destroy_object(wow_task_order_process *process,
    wow_cleanup_handle *entry)
{
    wow_menu_client_object *object;
    if (!process || !entry || entry->bType != wow_cleanup_provider_current()->menu_type ||
            entry->pOwner != process || !(object = entry->phead)) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    if (IsMenu(object->native) && !DestroyMenu(object->native)) return FALSE;
    return wow_menu_client_retire_destroyed(process);
}

void WINAPI wow_menu_client_cleanup(wow_cleanup_context *context,
    wow_cleanup_handle *entry)
{
    /* _WOWCleanup selects by process and creator task. This is only its
     * native destruction leaf; failed release must reach the caller. */
    if (!context->thread || !wow_menu_client_destroy_object(
            context->thread->ppi, entry))
        context->object_release_failed = TRUE;
}
