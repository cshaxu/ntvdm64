#include "include/wow_gdi_alias.h"

#define MVDM_WOW_GDI_SLOT_COUNT 0x4000u
/* Original WOW class/CTLCOLOR consumers reserve values through
 * the selected XP COLOR_ENDCOLORS for system-color pseudo-brushes.
 * A fresh worker-local table must not issue those values as real objects. */
#define MVDM_WOW_GDI_FIRST_SLOT ((WOW_GDI_SYSTEM_COLOR_END >> 2) + 1u)

typedef struct mvdm_wow_gdi_alias_table {
    SRWLOCK lock;
    HANDLE native[MVDM_WOW_GDI_SLOT_COUNT];
} mvdm_wow_gdi_alias_table;

static mvdm_wow_gdi_alias_table table = { SRWLOCK_INIT };

WORD __cdecl mvdm_wow_gdi_handle_from_native(HANDLE native)
{
    DWORD index;
    DWORD free_index = 0;

    if (native == NULL) return 0;
    AcquireSRWLockExclusive(&table.lock);
    for (index = MVDM_WOW_GDI_FIRST_SLOT; index < MVDM_WOW_GDI_SLOT_COUNT; ++index) {
        if (table.native[index] == native) {
            ReleaseSRWLockExclusive(&table.lock);
            return (WORD)(index << 2);
        }
        if (free_index == 0 && table.native[index] == NULL)
            free_index = index;
    }
    if (free_index != 0) {
        table.native[free_index] = native;
        ReleaseSRWLockExclusive(&table.lock);
        return (WORD)(free_index << 2);
    }
    ReleaseSRWLockExclusive(&table.lock);
    SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    return 0;
}

HANDLE __cdecl mvdm_wow_gdi_handle_to_native(WORD guest)
{
    DWORD index = (DWORD)(guest >> 2);
    HANDLE native;

    if (index == 0) return NULL;
    AcquireSRWLockShared(&table.lock);
    native = table.native[index];
    ReleaseSRWLockShared(&table.lock);
    /* An unallocated nonzero index must remain invalid to native GDI.  NULL
     * is a meaningful DC input (screen DC) and would change original failure
     * behavior for a stale/free guest slot. */
    return native ? native : INVALID_HANDLE_VALUE;
}

void __cdecl mvdm_wow_gdi_handle_retire(WORD guest)
{
    DWORD index = (DWORD)(guest >> 2);

    if (index == 0) return;
    AcquireSRWLockExclusive(&table.lock);
    table.native[index] = NULL;
    ReleaseSRWLockExclusive(&table.lock);
}

/* Retire the caller's alias on native deletion success, before WOW can turn a
 * native failure into compatibility success. GDI can retain selected objects
 * or cached handle metadata after accepting deletion; queries of that metadata
 * are not an ownership test. Keep native batching and return/error semantics. */
static void complete_native_delete(HANDLE native, BOOL accepted)
{
    DWORD error = GetLastError();
    DWORD index;
    if (accepted && native) {
        for (index = MVDM_WOW_GDI_FIRST_SLOT; index < MVDM_WOW_GDI_SLOT_COUNT; ++index) {
            if (table.native[index] == native) {
                table.native[index] = NULL;
                break;
            }
        }
    }
    ReleaseSRWLockExclusive(&table.lock);
    SetLastError(error);
}

BOOL __cdecl mvdm_wow_gdi_delete_object(HGDIOBJ object)
{
    BOOL result;
    AcquireSRWLockExclusive(&table.lock);
    result = DeleteObject(object);
    complete_native_delete(object, result);
    return result;
}

BOOL __cdecl mvdm_wow_gdi_delete_dc(HDC dc)
{
    BOOL result;
    AcquireSRWLockExclusive(&table.lock);
    result = DeleteDC(dc);
    complete_native_delete(dc, result);
    return result;
}

HMETAFILE __cdecl mvdm_wow_gdi_close_metafile(HDC dc)
{
    HMETAFILE result;
    AcquireSRWLockExclusive(&table.lock);
    result = CloseMetaFile(dc);
    complete_native_delete(dc, result != NULL);
    return result;
}
