/* Calls the actual nt_vga.c painter, with only the native invalidation sink
 * replaced. Source/destination sentinels cover valid full frames and edge rectangles. */
#include <windows.h>
#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <gvi.h>
#include <gmi.h>
#include <gfx_upd.h>
#include <egagraph.h>
#include <egacpu.h>
#include <egaports.h>
#include <conapi.h>
#include <nt_graph.h>
#include <stdio.h>
#include <string.h>
#undef CloseHandle

SCREEN_DESCRIPTION sc;
DISPLAY_GLOBS PCDisplay;
struct EGA_GLOBALS EGA_GRAPH;
int host_screen_scale=2;
byte *EGA_planes;
static unsigned mvdm_host_host_test_invalidations;
static SMALL_RECT mvdm_host_host_test_damage;
BOOL WINAPI InvalidateConsoleDIBits(HANDLE output, PSMALL_RECT rect)
{ (void)output; ++mvdm_host_host_test_invalidations; mvdm_host_host_test_damage=*rect; return TRUE; }
#define MVDM_HOST_HOST_TEST_CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line %d\n",__LINE__);return 1;} } while(0)

int main(void)
{
    enum { MVDM_HOST_HOST_TEST_WIDTH=640,MVDM_HOST_HOST_TEST_HEIGHT=480,MVDM_HOST_HOST_TEST_PITCH=1024,MVDM_HOST_HOST_TEST_GUARD=64 };
    BYTE *src,*dst;BITMAPINFO info={0};unsigned x,y;
    src=HeapAlloc(GetProcessHeap(),0,4*EGA_PLANE_SIZE);
    dst=HeapAlloc(GetProcessHeap(),0,MVDM_HOST_HOST_TEST_WIDTH*MVDM_HOST_HOST_TEST_HEIGHT+2*MVDM_HOST_HOST_TEST_GUARD);
    MVDM_HOST_HOST_TEST_CHECK(src && dst);
    EGA_planes=src;set_regen_ptr1(src);PCDisplay.offset_per_line=MVDM_HOST_HOST_TEST_PITCH;
    sc.ScreenBufHandle=(HANDLE)1;sc.PC_W_Width=MVDM_HOST_HOST_TEST_WIDTH;sc.PC_W_Height=MVDM_HOST_HOST_TEST_HEIGHT;
    sc.ConsoleBufInfo.hMutex=CreateMutex(NULL,FALSE,NULL);
    MVDM_HOST_HOST_TEST_CHECK(sc.ConsoleBufInfo.hMutex);
    info.bmiHeader.biWidth=MVDM_HOST_HOST_TEST_WIDTH;info.bmiHeader.biHeight=-MVDM_HOST_HOST_TEST_HEIGHT;
    info.bmiHeader.biBitCount=8;
    sc.ConsoleBufInfo.lpBitMapInfo=&info;sc.ConsoleBufInfo.lpBitMap=dst+MVDM_HOST_HOST_TEST_GUARD;
    for(y=0;y<MVDM_HOST_HOST_TEST_HEIGHT;++y)for(x=0;x<MVDM_HOST_HOST_TEST_PITCH;++x)
        src[y*MVDM_HOST_HOST_TEST_PITCH+x]=(BYTE)(1+(x+3*y)%253);
    memset(dst,0xa5,MVDM_HOST_HOST_TEST_WIDTH*MVDM_HOST_HOST_TEST_HEIGHT+2*MVDM_HOST_HOST_TEST_GUARD);
    nt_v7vga_hi_graph_std(0,0,0,MVDM_HOST_HOST_TEST_WIDTH,MVDM_HOST_HOST_TEST_HEIGHT);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_invalidations==1 && mvdm_host_host_test_damage.Right==639 && mvdm_host_host_test_damage.Bottom==479);
    for(y=0;y<MVDM_HOST_HOST_TEST_HEIGHT;++y)MVDM_HOST_HOST_TEST_CHECK(!memcmp(dst+MVDM_HOST_HOST_TEST_GUARD+y*MVDM_HOST_HOST_TEST_WIDTH,src+y*MVDM_HOST_HOST_TEST_PITCH,MVDM_HOST_HOST_TEST_WIDTH));
    for(x=0;x<MVDM_HOST_HOST_TEST_GUARD;++x)MVDM_HOST_HOST_TEST_CHECK(dst[x]==0xa5 && dst[MVDM_HOST_HOST_TEST_GUARD+MVDM_HOST_HOST_TEST_WIDTH*MVDM_HOST_HOST_TEST_HEIGHT+x]==0xa5);
    memset(dst+MVDM_HOST_HOST_TEST_GUARD,0,MVDM_HOST_HOST_TEST_WIDTH*MVDM_HOST_HOST_TEST_HEIGHT);
    nt_v7vga_hi_graph_std(100,638,478,2,2);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_damage.Right==639 && mvdm_host_host_test_damage.Bottom==479);
    MVDM_HOST_HOST_TEST_CHECK(dst[MVDM_HOST_HOST_TEST_GUARD+478*MVDM_HOST_HOST_TEST_WIDTH+638]==src[100]);
    MVDM_HOST_HOST_TEST_CHECK(dst[MVDM_HOST_HOST_TEST_GUARD+479*MVDM_HOST_HOST_TEST_WIDTH+639]==src[100+MVDM_HOST_HOST_TEST_PITCH+1]);
    MVDM_HOST_HOST_TEST_CHECK(dst[MVDM_HOST_HOST_TEST_GUARD+478*MVDM_HOST_HOST_TEST_WIDTH+637]==0 && dst[MVDM_HOST_HOST_TEST_GUARD+477*MVDM_HOST_HOST_TEST_WIDTH+639]==0);
    nt_v7vga_hi_graph_std(4*EGA_PLANE_SIZE-2,0,0,2,1);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_damage.Right==1 && mvdm_host_host_test_damage.Bottom==0);
    /* Original vga_split_graph_update emits an empty top section at split 0. */
    nt_v7vga_hi_graph_std(0,0,0,MVDM_HOST_HOST_TEST_WIDTH,0);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_invalidations==3);
    /* The visible window can be smaller than the backing bitmap. */
    sc.PC_W_Width=638;sc.PC_W_Height=478;
    memset(dst+MVDM_HOST_HOST_TEST_GUARD,0,MVDM_HOST_HOST_TEST_WIDTH*MVDM_HOST_HOST_TEST_HEIGHT);
    nt_v7vga_hi_graph_std(0,636,476,4,4);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_invalidations==4 && mvdm_host_host_test_damage.Left==636 && mvdm_host_host_test_damage.Top==476);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_damage.Right==637 && mvdm_host_host_test_damage.Bottom==477);
    for(y=0;y<MVDM_HOST_HOST_TEST_HEIGHT;++y)for(x=0;x<MVDM_HOST_HOST_TEST_WIDTH;++x)
        MVDM_HOST_HOST_TEST_CHECK(dst[MVDM_HOST_HOST_TEST_GUARD+y*MVDM_HOST_HOST_TEST_WIDTH+x]==((x>=636 && x<638 && y>=476 && y<478)
              ? src[(y-476)*MVDM_HOST_HOST_TEST_PITCH+x-636] : 0));
    nt_v7vga_hi_graph_std(4*EGA_PLANE_SIZE-2,0,0,4,2);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_invalidations==5 && mvdm_host_host_test_damage.Right==1 && mvdm_host_host_test_damage.Bottom==0);
    nt_v7vga_hi_graph_std(0,638,0,1,1);
    nt_v7vga_hi_graph_std(0,0,478,1,1);
    PCDisplay.offset_per_line=0;
    nt_v7vga_hi_graph_std(0,0,0,1,1);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_invalidations==5);
    for(x=0;x<MVDM_HOST_HOST_TEST_GUARD;++x)MVDM_HOST_HOST_TEST_CHECK(dst[x]==0xa5 && dst[MVDM_HOST_HOST_TEST_GUARD+MVDM_HOST_HOST_TEST_WIDTH*MVDM_HOST_HOST_TEST_HEIGHT+x]==0xa5);
    /* Standard VGA paths use pixels, doubled rows or groups of four bytes. */
    sc.PC_W_Width=MVDM_HOST_HOST_TEST_WIDTH;sc.PC_W_Height=MVDM_HOST_HOST_TEST_HEIGHT;
    PCDisplay.offset_per_line=MVDM_HOST_HOST_TEST_PITCH;
    nt_vga_graph_std(0,0,0,0,1);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_invalidations==5);
    nt_vga_graph_std(0,319,239,2,2);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_invalidations==6 && mvdm_host_host_test_damage.Right==639 && mvdm_host_host_test_damage.Bottom==479);
    MVDM_HOST_HOST_TEST_CHECK(dst[MVDM_HOST_HOST_TEST_GUARD+479*MVDM_HOST_HOST_TEST_WIDTH+639]==src[0]);
    src[4*EGA_PLANE_SIZE-1]=0x37;
    nt_vga_med_graph_std(EGA_PLANE_SIZE-1,0,0,2,2);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_invalidations==7 && mvdm_host_host_test_damage.Right==7 && mvdm_host_host_test_damage.Bottom==1);
    MVDM_HOST_HOST_TEST_CHECK(dst[MVDM_HOST_HOST_TEST_GUARD+MVDM_HOST_HOST_TEST_WIDTH+7]==src[4*EGA_PLANE_SIZE-1]);
    nt_vga_hi_graph_std(EGA_PLANE_SIZE-1,0,0,2,2);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_invalidations==8 && mvdm_host_host_test_damage.Right==7 && mvdm_host_host_test_damage.Bottom==0);
    nt_vga_med_graph_std(0,0,0,1,0);
    nt_vga_hi_graph_std(0,0,0,1,0);
    PCDisplay.offset_per_line=0;
    nt_vga_med_graph_std(0,0,0,1,1);
    nt_vga_hi_graph_std(0,0,0,1,1);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_invalidations==8);
    for(x=0;x<MVDM_HOST_HOST_TEST_GUARD;++x)MVDM_HOST_HOST_TEST_CHECK(dst[x]==0xa5 && dst[MVDM_HOST_HOST_TEST_GUARD+MVDM_HOST_HOST_TEST_WIDTH*MVDM_HOST_HOST_TEST_HEIGHT+x]==0xa5);
    CloseHandle(sc.ConsoleBufInfo.hMutex);
    HeapFree(GetProcessHeap(),0,src);HeapFree(GetProcessHeap(),0,dst);
    puts("PASS actual packed painter: 640x480, pitched rows, valid edge damage, source end, sentinels");
    return 0;
}
