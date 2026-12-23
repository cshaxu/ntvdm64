#include "compat/include/wow_gdi_alias.h"
#include <intrin.h>
enum { slots = 1 << 14, reserved = WOW_GDI_SYSTEM_COLOR_END/4+1 };
static SRWLOCK aliases = SRWLOCK_INIT;
static HANDLE objects[slots];
static WORD chains[slots], links[slots];
static DWORD used[slots/32] = {(1u << reserved)-1};

static WORD *index_of(HANDLE h) {
    ULONG_PTR key = (ULONG_PTR)h;
    WORD *entry = &chains[(key ^ (key >> 16)) % slots];
    for (; *entry && objects[*entry] != h; entry = &links[*entry]) {}
    return entry;
}
WORD mvdm_wow_gdi_handle_from_native(HANDLE h) {
    if (!h) return 0;
    AcquireSRWLockExclusive(&aliases);
    WORD *entry = index_of(h);
    for (DWORD i = 0; !*entry && i < ARRAYSIZE(used); ++i) {
        DWORD bit;
        if (_BitScanForward(&bit,~used[i])) {
            used[i] |= 1u << bit;
            *entry = (WORD)(32*i+bit);
            objects[*entry] = h;
        }
    }
    WORD result = (WORD)(*entry * 4);
    ReleaseSRWLockExclusive(&aliases);
    if (!result) SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    return result;
}
HANDLE mvdm_wow_gdi_handle_to_native(WORD id) {
    AcquireSRWLockShared(&aliases);
    HANDLE h = objects[id/4];
    ReleaseSRWLockShared(&aliases);
    return id && !h ? INVALID_HANDLE_VALUE : h;
}
static void remove_alias(HANDLE h, WORD id) {
    AcquireSRWLockExclusive(&aliases);
    if (!h) h = objects[id/4];
    if (h) {
        WORD *entry = index_of(h), i = *entry;
        if (i) {
            *entry = links[i];
            links[i] = 0;
            objects[i] = NULL;
            used[i/32] &= ~(1u << (i%32));
        }
    }
    ReleaseSRWLockExclusive(&aliases);
}
void mvdm_wow_gdi_handle_retire(WORD id) { remove_alias(NULL,id); }
BOOL mvdm_wow_gdi_delete_object(HGDIOBJ obj) {
    BOOL ok = DeleteObject(obj);
    if (ok) remove_alias(obj,0);
    return ok;
}
BOOL mvdm_wow_gdi_delete_dc(HDC dc) {
    BOOL ok = DeleteDC(dc);
    if (ok) remove_alias(dc,0);
    return ok;
}
HMETAFILE mvdm_wow_gdi_close_metafile(HDC dc) {
    HMETAFILE result = CloseMetaFile(dc);
    if (result) remove_alias(dc,0);
    return result;
}
