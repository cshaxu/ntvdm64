#include <windows.h>
#include "native.inc"
typedef struct { WORD wStatus,wFmt; HANDLE Data; } non_mvdm_client_test_dde_data,*non_mvdm_client_test_pdde_data;
#define NON_MVDM_CLIENT_TEST_DDE_FRELEASE 0x2000
#include <stdio.h>

#define NON_MVDM_CLIENT_TEST_CHECK(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
static HGLOBAL non_mvdm_client_test_data(WORD format, WORD status, HANDLE nested)
{
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(non_mvdm_client_test_dde_data));
    non_mvdm_client_test_pdde_data p;
    if (!h) return NULL;
    p = GlobalLock(h);
    if (!p) { GlobalFree(h); return NULL; }
    p->wStatus = status; p->wFmt = format; p->Data = nested;
    GlobalUnlock(h);
    return h;
}

int __cdecl main(void)
{
    HGLOBAL outer, inner;
    HBITMAP bitmap;
    BITMAP bitmap_info;
    unsigned mode;
    NON_MVDM_CLIENT_TEST_CHECK(sizeof(non_mvdm_client_test_dde_data) == 8 && FIELD_OFFSET(non_mvdm_client_test_dde_data, Data) == 4);
    outer = non_mvdm_client_test_data(CF_TEXT, 0, NULL);
    NON_MVDM_CLIENT_TEST_CHECK(outer);
    compat_wow_drop(outer, FALSE, TRUE);
    NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(outer) != GMEM_INVALID_HANDLE);
    NON_MVDM_CLIENT_TEST_CHECK((GlobalFlags(outer) & GMEM_LOCKCOUNT) == 0);
    compat_wow_drop(outer, TRUE, TRUE);
    NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(outer) == GMEM_INVALID_HANDLE);
    for (mode = 0; mode < 2; ++mode) {
        bitmap = CreateBitmap(2, 2, 1, 1, NULL);
        NON_MVDM_CLIENT_TEST_CHECK(bitmap);
        outer = non_mvdm_client_test_data(CF_BITMAP, NON_MVDM_CLIENT_TEST_DDE_FRELEASE, bitmap);
        NON_MVDM_CLIENT_TEST_CHECK(outer);
        compat_wow_drop(outer, FALSE, mode);
        NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(outer) == GMEM_INVALID_HANDLE);
        if (mode) { GdiFlush(); NON_MVDM_CLIENT_TEST_CHECK(GetObject(bitmap, sizeof(bitmap_info), &bitmap_info) == 0); }
        else { NON_MVDM_CLIENT_TEST_CHECK(GetObjectType(bitmap) == OBJ_BITMAP); NON_MVDM_CLIENT_TEST_CHECK(DeleteObject(bitmap)); }
    }
    inner = GlobalAlloc(GMEM_MOVEABLE, 32);
    NON_MVDM_CLIENT_TEST_CHECK(inner);
    outer = non_mvdm_client_test_data(CF_DIB, NON_MVDM_CLIENT_TEST_DDE_FRELEASE, inner);
    NON_MVDM_CLIENT_TEST_CHECK(outer);
    compat_wow_drop(outer, FALSE, FALSE);
    NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(outer) == GMEM_INVALID_HANDLE);
    NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(inner) == GMEM_INVALID_HANDLE);
    outer = non_mvdm_client_test_data(CF_DIB, NON_MVDM_CLIENT_TEST_DDE_FRELEASE, NULL);
    NON_MVDM_CLIENT_TEST_CHECK(outer);
    compat_wow_drop(outer, FALSE, TRUE);
    NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(outer) == GMEM_INVALID_HANDLE);
    compat_wow_drop(NULL, FALSE, FALSE);
    for (mode = 0; mode < 2; ++mode) {
        HDC dc = CreateMetaFile(NULL);
        HMETAFILE metafile;
        LPMETAFILEPICT picture;
        HENHMETAFILE enhanced;
        NON_MVDM_CLIENT_TEST_CHECK(dc);
        NON_MVDM_CLIENT_TEST_CHECK(MoveToEx(dc, 0, 0, NULL) && LineTo(dc, 2, 2));
        metafile = CloseMetaFile(dc);
        NON_MVDM_CLIENT_TEST_CHECK(metafile && GetMetaFileBitsEx(metafile, 0, NULL) > 0);
        inner = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(METAFILEPICT));
        NON_MVDM_CLIENT_TEST_CHECK(inner);
        picture = GlobalLock(inner);
        NON_MVDM_CLIENT_TEST_CHECK(picture);
        picture->hMF = metafile;
        GlobalUnlock(inner);
        outer = non_mvdm_client_test_data(mode ? CF_DSPMETAFILEPICT : CF_METAFILEPICT, NON_MVDM_CLIENT_TEST_DDE_FRELEASE, inner);
        NON_MVDM_CLIENT_TEST_CHECK(outer);
        compat_wow_drop(outer, FALSE, TRUE);
        NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(outer) == GMEM_INVALID_HANDLE);
        NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(inner) == GMEM_INVALID_HANDLE);
        NON_MVDM_CLIENT_TEST_CHECK(GetMetaFileBitsEx(metafile, 0, NULL) == 0);
        dc = CreateEnhMetaFile(NULL, NULL, NULL, NULL);
        NON_MVDM_CLIENT_TEST_CHECK(dc);
        NON_MVDM_CLIENT_TEST_CHECK(MoveToEx(dc, 0, 0, NULL) && LineTo(dc, 2, 2));
        enhanced = CloseEnhMetaFile(dc);
        NON_MVDM_CLIENT_TEST_CHECK(enhanced && GetEnhMetaFileBits(enhanced, 0, NULL) > 0);
        outer = non_mvdm_client_test_data(mode ? CF_DSPENHMETAFILE : CF_ENHMETAFILE, NON_MVDM_CLIENT_TEST_DDE_FRELEASE, enhanced);
        NON_MVDM_CLIENT_TEST_CHECK(outer);
        compat_wow_drop(outer, FALSE, TRUE);
        NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(outer) == GMEM_INVALID_HANDLE);
        NON_MVDM_CLIENT_TEST_CHECK(GetEnhMetaFileBits(enhanced, 0, NULL) == 0);
    }
    for (mode = 0; mode < 2; ++mode) {
        struct { WORD version, count; PALETTEENTRY entries[2]; } pal =
            {0x300, 2, {{0,0,0,0}, {255,255,255,0}}};
        HPALETTE palette = CreatePalette((LOGPALETTE *)&pal);
        PALETTEENTRY entries[2];
        NON_MVDM_CLIENT_TEST_CHECK(palette && GetPaletteEntries(palette, 0, 2, entries) == 2);
        outer = non_mvdm_client_test_data(CF_PALETTE, NON_MVDM_CLIENT_TEST_DDE_FRELEASE, palette);
        NON_MVDM_CLIENT_TEST_CHECK(outer);
        compat_wow_drop(outer, FALSE, mode);
        GdiFlush();
        NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(outer) == GMEM_INVALID_HANDLE);
        NON_MVDM_CLIENT_TEST_CHECK(GetPaletteEntries(palette, 0, 2, entries) == (mode ? 0u : 2u));
        if (!mode) NON_MVDM_CLIENT_TEST_CHECK(DeleteObject(palette));
    }
    bitmap = CreateBitmap(2, 2, 1, 1, NULL);
    NON_MVDM_CLIENT_TEST_CHECK(bitmap);
    outer = non_mvdm_client_test_data(CF_DSPBITMAP, NON_MVDM_CLIENT_TEST_DDE_FRELEASE, bitmap);
    NON_MVDM_CLIENT_TEST_CHECK(outer);
    compat_wow_drop(outer, FALSE, TRUE);
    GdiFlush();
    NON_MVDM_CLIENT_TEST_CHECK(GlobalFlags(outer) == GMEM_INVALID_HANDLE);
    NON_MVDM_CLIENT_TEST_CHECK(GetObject(bitmap, sizeof(bitmap_info), &bitmap_info) == 0);
    outer = non_mvdm_client_test_data(CF_TEXT, NON_MVDM_CLIENT_TEST_DDE_FRELEASE, (HANDLE)0x12345678);
    NON_MVDM_CLIENT_TEST_CHECK(outer);
    compat_wow_drop(outer, TRUE, TRUE);
    bitmap = CreateBitmap(2, 2, 1, 1, NULL);
    NON_MVDM_CLIENT_TEST_CHECK(bitmap);
    outer = non_mvdm_client_test_data(CF_BITMAP, NON_MVDM_CLIENT_TEST_DDE_FRELEASE, bitmap);
    NON_MVDM_CLIENT_TEST_CHECK(outer);
    compat_wow_drop(outer, TRUE, TRUE);
    puts("WOW_ORIGINAL_DDE_FREE_OK release override bitmap palette dib metafile enhanced display-formats null");
    return 0;
}
