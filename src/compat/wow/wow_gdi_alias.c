#include "compat/wow/wow_gdi_alias_interface.h"
#include <intrin.h>
enum { COMPAT_WOW_SLOTS = 1 << 14, COMPAT_WOW_RESERVED = COMPAT_WOW_GDI_SYSTEM_COLOR_END/4+1 };
static SRWLOCK compat_wow_aliases = SRWLOCK_INIT;
static HANDLE compat_wow_objects[COMPAT_WOW_SLOTS];
static WORD compat_wow_chains[COMPAT_WOW_SLOTS], compat_wow_links[COMPAT_WOW_SLOTS];
static DWORD compat_wow_used[COMPAT_WOW_SLOTS/32] = {(1u << COMPAT_WOW_RESERVED)-1};

static WORD *compat_wow_index_of(HANDLE h) {
    ULONG_PTR key = (ULONG_PTR)h;
    WORD *entry = &compat_wow_chains[(key ^ (key >> 16)) % COMPAT_WOW_SLOTS];
    for (; *entry && compat_wow_objects[*entry] != h; entry = &compat_wow_links[*entry]) {}
    return entry;
}
WORD mvdm_wow_gdi_handle_from_native(HANDLE h) {
    if (!h) return 0;
    AcquireSRWLockExclusive(&compat_wow_aliases);
    WORD *entry = compat_wow_index_of(h);
    for (DWORD i = 0; !*entry && i < ARRAYSIZE(compat_wow_used); ++i) {
        DWORD bit;
        if (_BitScanForward(&bit,~compat_wow_used[i])) {
            compat_wow_used[i] |= 1u << bit;
            *entry = (WORD)(32*i+bit);
            compat_wow_objects[*entry] = h;
        }
    }
    WORD result = (WORD)(*entry * 4);
    ReleaseSRWLockExclusive(&compat_wow_aliases);
    if (!result) SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    return result;
}
HANDLE mvdm_wow_gdi_handle_to_native(WORD id) {
    AcquireSRWLockShared(&compat_wow_aliases);
    HANDLE h = compat_wow_objects[id/4];
    ReleaseSRWLockShared(&compat_wow_aliases);
    return id && !h ? INVALID_HANDLE_VALUE : h;
}
static void compat_wow_remove_alias(HANDLE h, WORD id) {
    AcquireSRWLockExclusive(&compat_wow_aliases);
    if (!h) h = compat_wow_objects[id/4];
    if (h) {
        WORD *entry = compat_wow_index_of(h), i = *entry;
        if (i) {
            *entry = compat_wow_links[i];
            compat_wow_links[i] = 0;
            compat_wow_objects[i] = NULL;
            compat_wow_used[i/32] &= ~(1u << (i%32));
        }
    }
    ReleaseSRWLockExclusive(&compat_wow_aliases);
}
void mvdm_wow_gdi_handle_retire(WORD id) { compat_wow_remove_alias(NULL,id); }
BOOL mvdm_wow_gdi_delete_object(HGDIOBJ obj) {
    BOOL ok = DeleteObject(obj);
    if (ok) compat_wow_remove_alias(obj,0);
    return ok;
}
BOOL mvdm_wow_gdi_delete_dc(HDC dc) {
    BOOL ok = DeleteDC(dc);
    if (ok) compat_wow_remove_alias(dc,0);
    return ok;
}
HMETAFILE mvdm_wow_gdi_close_metafile(HDC dc) {
    HMETAFILE result = CloseMetaFile(dc);
    if (result) compat_wow_remove_alias(dc,0);
    return result;
}
