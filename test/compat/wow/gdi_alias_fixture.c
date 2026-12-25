/*
 * Worker-local replacement contract for the unavailable NT4 GdiQueryTable.
 *
 * The original WOW16 alias is only a 14-bit table index shifted by two.  It
 * has no guest-visible generation or type field: a released index may denote
 * a later object when the native table reuses it.  Keep that observable rule
 * explicit, while ensuring a released nonzero alias cannot be mistaken for
 * a NULL/screen DC by a native GDI call.
 */
#include <windows.h>
#include <stdio.h>

#include "compat/wow/wow_gdi_alias_interface.h"

static int compat_wow_test_fail(const char *what)
{
    printf("FAIL %s\n", what);
    return 1;
}

static int compat_wow_test_native_lifetime(void)
{
    unsigned round, i;
    WORD slots[7];
    HGDIOBJ objects[7];
    struct { WORD version, count; PALETTEENTRY entries[2]; } palette = {0x300, 2, {{0}}};
    BITMAPINFO dib = {0};
    PVOID bits;
    HDC dc;
    HGDIOBJ old;
    HPEN selected;
    BOOL accepted;
    WORD alias;
    HMETAFILE metafile;
    dib.bmiHeader.biSize = sizeof(dib.bmiHeader);
    dib.bmiHeader.biWidth = 2; dib.bmiHeader.biHeight = 2;
    dib.bmiHeader.biPlanes = 1; dib.bmiHeader.biBitCount = 32;
    for (round = 0; round != 32; ++round) {
        objects[0] = CreateSolidBrush(RGB(1,2,3));
        objects[1] = CreatePen(PS_SOLID, 1, RGB(2,3,4));
        objects[2] = CreateFontW(12,0,0,0,0,0,0,0,0,0,0,0,0,L"Arial");
        objects[3] = CreateBitmap(2,2,1,1,NULL);
        objects[4] = CreateRectRgn(0,0,2,2);
        objects[5] = CreatePalette((LOGPALETTE *)&palette);
        objects[6] = CreateDIBSection(NULL, &dib, DIB_RGB_COLORS, &bits, NULL, 0);
        for (i = 0; i != 7; ++i) {
            if (!objects[i]) return compat_wow_test_fail("native-create");
            slots[i] = mvdm_wow_gdi_handle_from_native(objects[i]);
            if (!slots[i]) return compat_wow_test_fail("native-map");
        }
        for (i = 0; i != 7; ++i) {
            BOOL deleted = mvdm_wow_gdi_delete_object(objects[i]);
            DWORD type = GetObjectType(objects[i]);
            HANDLE mapped = mvdm_wow_gdi_handle_to_native(slots[i]);
            if (!deleted || mapped != INVALID_HANDLE_VALUE) {
                printf("round=%u kind=%u native=%p deleted=%d type=%lu mapped=%p\n",
                    round, i, objects[i], deleted, type, mapped);
                return compat_wow_test_fail("native-delete-retirement");
            }
        }
    }
    dc = CreateCompatibleDC(NULL);
    selected = CreatePen(PS_SOLID, 1, RGB(3,4,5));
    if (!dc || !selected) return compat_wow_test_fail("selected-create");
    old = SelectObject(dc, selected);
    alias = mvdm_wow_gdi_handle_from_native(selected);
    if (mvdm_wow_gdi_delete_dc((HDC)selected) ||
        mvdm_wow_gdi_handle_to_native(alias) != selected)
        return compat_wow_test_fail("failed-delete-retains-alias");
    /* Native success relinquishes this alias even if GDI retains a selected
     * object internally. Native failure must not retire it when WOW later
     * normalizes the guest result to TRUE. */
    accepted = mvdm_wow_gdi_delete_object(selected);
    if (accepted) {
        if (mvdm_wow_gdi_handle_to_native(alias) != INVALID_HANDLE_VALUE)
            return compat_wow_test_fail("selected-accepted-delete");
    } else if (mvdm_wow_gdi_handle_to_native(alias) != selected) {
        return compat_wow_test_fail("selected-rejected-delete");
    }
    SelectObject(dc, old);
    if (!accepted && (!mvdm_wow_gdi_delete_object(selected) ||
        mvdm_wow_gdi_handle_to_native(alias) != INVALID_HANDLE_VALUE))
        return compat_wow_test_fail("deselected-delete");
    alias = mvdm_wow_gdi_handle_from_native(dc);
    if (!mvdm_wow_gdi_delete_dc(dc) ||
        mvdm_wow_gdi_handle_to_native(alias) != INVALID_HANDLE_VALUE)
        return compat_wow_test_fail("dc-retirement");
    dc = CreateMetaFileW(NULL);
    if (!dc) return compat_wow_test_fail("metafile-create");
    alias = mvdm_wow_gdi_handle_from_native(dc);
    metafile = mvdm_wow_gdi_close_metafile(dc);
    if (!metafile || mvdm_wow_gdi_handle_to_native(alias) != INVALID_HANDLE_VALUE)
        return compat_wow_test_fail("metafile-dc-retirement");
    DeleteMetaFile(metafile);
    puts("WOW_GDI_NATIVE_LIFETIME_OK objects=224 selected-result failure dc metafile");
    return 0;
}

int main(void)
{
    HANDLE first = (HANDLE)(ULONG_PTR)0x11111111;
    /* Same low 14 bits as first, outside the XP native index range. */
    HANDLE replacement = (HANDLE)(ULONG_PTR)0x22225111;
    WORD alias;
    WORD i;

    if (compat_wow_test_native_lifetime()) return 1;

    if (mvdm_wow_gdi_handle_from_native(NULL) != 0 ||
        mvdm_wow_gdi_handle_to_native(0) != NULL) {
        return compat_wow_test_fail("zero");
    }

    alias = mvdm_wow_gdi_handle_from_native(first);
    if (alias <= COMPAT_WOW_GDI_SYSTEM_COLOR_END || (alias & 3) != 0 ||
        mvdm_wow_gdi_handle_from_native(first) != alias ||
        mvdm_wow_gdi_handle_to_native(alias) != first) {
        return compat_wow_test_fail("stable-alias");
    }

    if (mvdm_wow_gdi_delete_object(first) ||
        mvdm_wow_gdi_handle_to_native(alias) != first) {
        return compat_wow_test_fail("native-object-failure-retains-alias");
    }

    mvdm_wow_gdi_handle_retire(alias);
    if (mvdm_wow_gdi_handle_to_native(alias) != INVALID_HANDLE_VALUE) {
        return compat_wow_test_fail("retired-is-nonnull-invalid");
    }

    if (mvdm_wow_gdi_handle_from_native(replacement) != alias ||
        mvdm_wow_gdi_handle_to_native(alias) != replacement) {
        return compat_wow_test_fail("original-slot-reuse");
    }
    mvdm_wow_gdi_handle_retire(alias);

    {
        HBRUSH brush = CreateSolidBrush(RGB(128,128,128));
        BOOL valid;
        if (!brush) return compat_wow_test_fail("native-brush-create");
        alias = mvdm_wow_gdi_handle_from_native(brush);
        valid = alias > COMPAT_WOW_GDI_SYSTEM_COLOR_END && mvdm_wow_gdi_handle_to_native(alias) == brush;
        mvdm_wow_gdi_handle_retire(alias);
        if (!DeleteObject(brush) || !valid) return compat_wow_test_fail("native-brush-alias");
    }

    for (i = (COMPAT_WOW_GDI_SYSTEM_COLOR_END >> 2) + 1; i < 0x4000; ++i) {
        HANDLE value = (HANDLE)(ULONG_PTR)(0x30000000u + i);
        if (mvdm_wow_gdi_handle_from_native(value) != (WORD)(i << 2)) {
            return compat_wow_test_fail("table-fill");
        }
    }
    SetLastError(ERROR_SUCCESS);
    if (mvdm_wow_gdi_handle_from_native((HANDLE)(ULONG_PTR)0x50000000) != 0 ||
        GetLastError() != ERROR_NOT_ENOUGH_MEMORY) {
        return compat_wow_test_fail("table-full");
    }

    /* Free nonadjacent slots from high to low, then fill in lowest-slot order.
     * Slot identity must not follow the native-key ordering of the index. */
    for (i = 0x3fff; i > (COMPAT_WOW_GDI_SYSTEM_COLOR_END >> 2); i -= 3) {
        mvdm_wow_gdi_handle_retire((WORD)(i << 2));
        mvdm_wow_gdi_handle_retire((WORD)(i << 2));
        if (i < 3) break;
    }
    for (i = (COMPAT_WOW_GDI_SYSTEM_COLOR_END >> 2) + 1; i < 0x4000; ++i) {
        HANDLE value = (HANDLE)(ULONG_PTR)(0x60004000u - i);
        if ((0x3fff - i) % 3 == 0 &&
            mvdm_wow_gdi_handle_from_native(value) != (WORD)(i << 2))
            return compat_wow_test_fail("sparse-reuse-native-order");
    }
    for (i = (COMPAT_WOW_GDI_SYSTEM_COLOR_END >> 2) + 1; i < 0x4000; ++i)
        mvdm_wow_gdi_handle_retire((WORD)(i << 2));
    if (mvdm_wow_gdi_handle_from_native(first) != alias)
        return compat_wow_test_fail("empty-index-reuse");
    mvdm_wow_gdi_handle_retire(alias);

    printf("WOW_GDI_ALIAS errors=0\n");
    return 0;
}
