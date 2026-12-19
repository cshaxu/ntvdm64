#include <windows.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
int main(void)
{
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP image = CreateBitmap(96,48,1,1,NULL);
    HGDIOBJ old = SelectObject(dc,image);
    RECT r = {0,0,96,48};
    int pixels[3] = {0};
    UINT flags[] = {0, DT_HIDEPREFIX, DT_PREFIXONLY};
    char run[1025];
    int lengths[] = {254,255,256,1024};
    SIZE expected;
    CHECK(dc && image && old);
    CHECK(GetTextExtentPoint32A(dc, "A&B", 3, &expected));
    CHECK(DrawTextA(dc,"A&&B",4,&r,DT_CALCRECT)==expected.cy && r.right==expected.cx);
    memset(run,'A',1024);
    run[0]='&';
    run[1024]=0;
    for (unsigned i=0;i<4;++i) {
        CHECK(GetTextExtentPoint32A(dc,run+1,lengths[i]-1,&expected));
        CHECK(DrawTextA(dc,run,lengths[i],&r,DT_CALCRECT)==expected.cy && r.right==expected.cx);
    }
    r.right=96;
    r.bottom=48;
    SetBkMode(dc,TRANSPARENT);
    for (int i=0;i<3;++i) {
        CHECK(PatBlt(dc,0,0,96,48,WHITENESS));
        CHECK(DrawTextA(dc,"&A",2,&r,flags[i]));
        for(int y=0;y<48;++y) for(int x=0;x<96;++x)
            pixels[i]+=GetPixel(dc,x,y)==0;
    }
    CHECK(pixels[0]>pixels[1] && pixels[1]>0 && pixels[2]>0 && pixels[2]<pixels[0]);
    SelectObject(dc,old);
    CHECK(DeleteObject(image) && DeleteDC(dc));
    return 0;
}
