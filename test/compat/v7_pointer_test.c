#include <stdio.h>
#include <string.h>
#include "graphics_sink.h"
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d\n",__LINE__); return 1; } } while (0)

int main(void)
{
    struct { BITMAPINFOHEADER h; RGBQUAD pal[256]; } info={{sizeof(BITMAPINFOHEADER),9,-6,1,8}};
    BYTE *pixels,before[12*6],mask[256];
    HANDLE mutex,buffer;
    SMALL_RECT full={0,0,8,5};
    current=ntvdm_console_graphics_create();
    CHECK(current && !ntvdm_console_graphics_attach_publisher(current,NULL));
    buffer=make_surface((BITMAPINFO *)&info,sizeof(info),DIB_RGB_COLORS,&pixels,&mutex);
    CHECK(buffer!=INVALID_HANDLE_VALUE);
    memset(pixels,0x35,sizeof(before)); memcpy(before,pixels,sizeof(before));
    memset(mask,0xff,128); memset(mask+128,0,128);
    mask[0]=0x7f;mask[128]=0x40;
    ntvdm_console_graphics_v7_pointer(mask,2,1,TRUE);
    CHECK(!notifications && !memcmp(before,pixels,sizeof(before)));
    CHECK(ntvdm_console_graphics_invalidate(buffer,&full)==1);
    ntvdm_console_graphics_v7_pointer(mask,2,1,TRUE);
    CHECK(notifications==2 && pixels[14]==0 && pixels[15]==(BYTE)(0x35^0xff) && pixels[16]==0x35);
    CHECK(pixels[21]==0x35 && pixels[22]==0x35 && pixels[23]==0x35);
    ntvdm_console_graphics_v7_pointer(mask,1,0,TRUE);
    CHECK(pixels[1]==0 && pixels[2]==(BYTE)(0x35^0xff) && pixels[14]==0x35);
    ntvdm_console_graphics_v7_pointer(NULL,0,0,FALSE);
    CHECK(!memcmp(pixels,before,sizeof(before)));
    ntvdm_console_graphics_v7_pointer(mask,8,5,TRUE);
    CHECK(pixels[68]==0 && pixels[69]==0x35);
    ntvdm_console_graphics_v7_pointer(mask,9,6,TRUE);
    ntvdm_console_graphics_v7_pointer(NULL,0,0,TRUE);
    CHECK(!memcmp(pixels,before,sizeof(before)));
    ntvdm_console_graphics_v7_pointer(mask,0,0,TRUE);
    ntvdm_console_graphics_begin_update();
    CHECK(!memcmp(pixels,before,sizeof(before)));
    pixels[0]=0xf0;
    ntvdm_console_graphics_v7_pointer(mask,0,0,TRUE);
    ntvdm_console_graphics_end_update();
    CHECK(pixels[0]==0);
    ntvdm_console_graphics_v7_pointer(NULL,0,0,FALSE);
    CHECK(pixels[0]==0xf0);
    CHECK(MvdmCloseConsoleHandle(buffer) && CloseHandle(mutex));
    ntvdm_console_graphics_destroy(current);
    puts("PASS V7 AND/XOR, clipping, movement, restore, damage and invalid inputs");
    return 0;
}
