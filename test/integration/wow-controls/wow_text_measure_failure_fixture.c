#include <windows.h>
#include "wow_draw_text.h"
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
int main(void)
{
    HDC dc = CreateCompatibleDC(NULL);
    RECT rect = {0, 0, 1, 30};
    DRAWTEXTPARAMS p = {sizeof(p), 0, 1, 2};
    char sample[] = "W";
    char truncated[16] = "abcdefghijk";
    TEXTMETRICA tm;
    CHECK(dc && GetTextMetricsA(dc, &tm));
    CHECK(!wow_draw_text(0x030a, dc, sample, -2, &rect, DT_CALCRECT, NULL));
    CHECK(wow_draw_text(0x0400, dc, sample, 1, &rect, DT_WORDBREAK, &p) == 1);
    CHECK(p.uiLengthDrawn == 0);
    CHECK(wow_draw_text(0x030a, dc, sample, 1, &rect, DT_WORDBREAK, &p) == tm.tmHeight);
    CHECK(p.uiLengthDrawn == 1);
    rect.right = 3;
    p.uiLengthDrawn = 0;
    CHECK(wow_draw_text(0x030a, dc, sample, 1, &rect, DT_WORDBREAK, &p) == 1);
    CHECK(!p.uiLengthDrawn);
    CHECK(wow_draw_text(0x030a, dc, sample, 1, &rect, DT_WORDBREAK|DT_CALCRECT, &p) == tm.tmHeight);
    CHECK(p.uiLengthDrawn == 1);
    truncated[15] = '!';
    rect.right = tm.tmAveCharWidth * 5;
    CHECK(wow_draw_text(0x030a, dc, truncated, 11, &rect, DT_END_ELLIPSIS|DT_MODIFYSTRING, NULL));
    CHECK(strstr(truncated,"...") && truncated[15] == '!');
    HFONT font = CreateFontA(-20,0,0,0,400,0,0,0,SHIFTJIS_CHARSET,0,0,0,0,"MS Gothic");
    HGDIOBJ old = SelectObject(dc,font);
    CHECK(font && old);
    if (GetTextCharset(dc) == SHIFTJIS_CHARSET) {
        char dbcs[] = "A\x82\xa0";
        CHECK(wow_draw_text(0x030a, dc, dbcs, 3, &rect, DT_CALCRECT, &p));
        CHECK(p.uiLengthDrawn == 2);
    }
    SelectObject(dc,old);
    CHECK(DeleteObject(font) && DeleteDC(dc));
    return 0;
}
