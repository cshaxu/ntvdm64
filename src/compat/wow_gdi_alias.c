#include "include/wow_gdi_alias.h"

#define MVDM_WOW_GDI_SLOT_COUNT 0x4000u
/* Original WOW class/CTLCOLOR consumers reserve values through
 * the selected XP COLOR_ENDCOLORS for system-color pseudo-brushes.
 * A fresh worker-local table must not issue those values as real objects. */
#define MVDM_WOW_GDI_FIRST_SLOT ((WOW_GDI_SYSTEM_COLOR_END >> 2) + 1u)

typedef struct mvdm_wow_gdi_alias_table {
    SRWLOCK lock;
    HANDLE native[MVDM_WOW_GDI_SLOT_COUNT];
    WORD ordered[MVDM_WOW_GDI_SLOT_COUNT];
    DWORD count, first_free;
} mvdm_wow_gdi_alias_table;

static mvdm_wow_gdi_alias_table table = {
    SRWLOCK_INIT, {0}, {0}, 0, MVDM_WOW_GDI_FIRST_SLOT
};

/* This is a sorted view of live slot numbers, not another handle owner.
 * Guest aliases stay stable; only the small index moves on insertion/removal.
 * The existing table lock protects both views and native deletion. */
static DWORD native_position(HANDLE native)
{
    DWORD low = 0, high = table.count;
    while (low < high) {
        DWORD mid = low + (high - low) / 2;
        if ((ULONG_PTR)table.native[table.ordered[mid]] < (ULONG_PTR)native)
            low = mid + 1;
        else high = mid;
    }
    return low;
}

static void remove_position(DWORD position)
{
    DWORD slot = table.ordered[position];
    --table.count;
    MoveMemory(&table.ordered[position], &table.ordered[position + 1],
        (table.count - position) * sizeof(*table.ordered));
    table.native[slot] = NULL;
    if (slot < table.first_free) table.first_free = slot;
}

WORD __cdecl mvdm_wow_gdi_handle_from_native(HANDLE native)
{
    DWORD position, free_index;

    if (native == NULL) return 0;
    AcquireSRWLockExclusive(&table.lock);
    position = native_position(native);
    if (position < table.count && table.native[table.ordered[position]] == native) {
        WORD guest = (WORD)(table.ordered[position] << 2);
        ReleaseSRWLockExclusive(&table.lock);
        return guest;
    }
    free_index = table.first_free;
    if (free_index < MVDM_WOW_GDI_SLOT_COUNT) {
        table.native[free_index] = native;
        MoveMemory(&table.ordered[position + 1], &table.ordered[position],
            (table.count - position) * sizeof(*table.ordered));
        table.ordered[position] = (WORD)free_index;
        ++table.count;
        do { ++table.first_free; }
        while (table.first_free < MVDM_WOW_GDI_SLOT_COUNT &&
            table.native[table.first_free] != NULL);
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
    if (table.native[index]) remove_position(native_position(table.native[index]));
    ReleaseSRWLockExclusive(&table.lock);
}

/* Retire the caller's alias on native deletion success, before WOW can turn a
 * native failure into compatibility success. GDI can retain selected objects
 * or cached handle metadata after accepting deletion; queries of that metadata
 * are not an ownership test. Keep native batching and return/error semantics. */
static void complete_native_delete(HANDLE native, BOOL accepted)
{
    DWORD error = GetLastError();
    DWORD position;
    if (accepted && native) {
        position = native_position(native);
        if (position < table.count && table.native[table.ordered[position]] == native)
            remove_position(position);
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
