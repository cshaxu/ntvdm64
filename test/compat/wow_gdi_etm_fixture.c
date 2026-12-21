#include <windows.h>
#include <winddi.h>
#include <prntfont.h>
#include <stddef.h>

/* Original wingdip.h: 24 SHORT fields followed by two WORD counts. */
C_ASSERT(sizeof(EXTTEXTMETRIC) == 52);
C_ASSERT(offsetof(EXTTEXTMETRIC, emKernPairs) == 48);
C_ASSERT(offsetof(EXTTEXTMETRIC, emKernTracks) == 50);
#include <stdio.h>
#include <string.h>
BOOL WINAPI GetETM(HDC,EXTTEXTMETRIC *);
#pragma comment(linker,"/alternatename:_GetETM@8=_GetETM")
#ifndef WOW_ETM_NATIVE
int __cdecl main(void)
{
    EXTTEXTMETRIC out = {0};
    if (GetETM(NULL,&out)) return 1;
    puts("WOW_GDI_ETM_RESULT_CONTRACT_OK");
    return 0;
}
#else
int __cdecl main(void)
{
    HDC dc = CreateCompatibleDC(NULL);
    HFONT font, old;
    EXTTEXTMETRIC direct, adapted;
    int result;
    BOOL actual;
    CHAR face[80];
    if (!dc) return 1;
    font = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH, "Arial");
    if (!font) { DeleteDC(dc); return 2; }
    old = (HFONT)SelectObject(dc, font);
    memset(&direct, 0, sizeof(direct));
    memset(&adapted, 0, sizeof(adapted));
    face[0] = 0;
    GetTextFaceA(dc, sizeof(face), face);
    result = ExtEscape(dc, GETEXTENDEDTEXTMETRICS, 0, NULL,
        sizeof(direct), (LPSTR)&direct);
    actual = GetETM(dc, &adapted);
    printf("native_face=%s escape=%d adapted=%d\n", face, result, actual);
    if (result > 0)
        direct.emKernPairs = (WORD)GetKerningPairsA(dc, 0, NULL);
    SelectObject(dc, old);
    DeleteObject(font);
    DeleteDC(dc);
    if (actual != (result > 0)) return 3;
    if (actual && memcmp(&direct, &adapted, sizeof(direct)) != 0) return 4;
    puts("WOW_GDI_ETM_NATIVE_BOUNDARY_OK");
    return 0;
}
#endif
