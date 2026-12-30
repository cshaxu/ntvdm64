/* Exercise the original video provider with a synthetic EGA plane and
 * controlled presentation calls. */
#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <gmi.h>
#include <gfx_upd.h>
#include <gvi.h>
#include <config.h>
#include <debug.h>
#include <egagraph.h>
#include <egacpu.h>
#include <egaports.h>
#include <conapi.h>
#include <nt_graph.h>
#include <nt_uis.h>
#include <host_rrr.h>
#include "mvdm_softpc_text_video.h"
#include <stdio.h>
#include <string.h>

DISPLAY_GLOBS PCDisplay;
struct EGA_GLOBALS EGA_GRAPH;
byte *EGA_planes;
int now_width,now_height;
static byte mvdm_host_host_test_planes[4*65536];
/* Native boundary substitutes only: exercise the production adapter without
 * importing a guest executor or inventing a different snapshot algorithm. */
SCREEN_DESCRIPTION sc;
UPDATE_ALG update_alg;
BOOL ConsoleInitialised,ConsoleNoUpdates;
static BOOL mvdm_host_host_test_requested_route,mvdm_host_host_test_async_active;
static unsigned mvdm_host_host_test_refreshed,mvdm_host_host_test_shaped,mvdm_host_host_test_stream_disabled;
static unsigned mvdm_host_host_test_palette_resolved;
static PALETTEENTRY palette[VGA_DAC_SIZE],mvdm_host_host_test_text_palette[16];
static PC_palette mvdm_host_host_test_colours[VGA_DAC_SIZE];
PC_palette *DAC=mvdm_host_host_test_colours;
half_word video_adapter=VGA, bg_col_mask;
int DAC_data_bits;
static int host_plane_mask=15, update_vlt;
static unsigned mvdm_host_host_test_text_updates;
#define IDLE_video() ((void)0)
#undef SetConsoleActiveScreenBuffer
#define SetConsoleActiveScreenBuffer(handle) FALSE
#define SetConsolePalette(handle,palette,flags) FALSE
#define SetPaletteEntries(p,start,count,entries) (memcpy(palette,entries,sizeof(palette)),++mvdm_host_host_test_palette_resolved)
static void NtvdmConsoleTextColours(const PALETTEENTRY *entries)
{ memcpy(mvdm_host_host_test_text_palette,entries,sizeof(mvdm_host_host_test_text_palette));++mvdm_host_host_test_text_updates; }
BOOL NtvdmConsoleTextRequested(BOOL *value){*value=mvdm_host_host_test_requested_route;return TRUE;}
BOOL ntvdm_console_video_async(BOOL value){mvdm_host_host_test_async_active=value;return TRUE;}
void disable_stream_io(void){++mvdm_host_host_test_stream_disabled;sc.ScreenState=WINDOWED;}
void nt_mark_screen_refresh(void){++mvdm_host_host_test_refreshed;}
void nt_cursor_size_changed(int x,int y){(void)x;(void)y;++mvdm_host_host_test_shaped;}
int DisplayErrorTerm(int code,DWORD error,char *file,int line)
{(void)code;(void)error;(void)file;(void)line;return 0;}
#define MVDM_HOST_HOST_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); return 1; } } while (0)

/* Actual C2 operation bodies; only original state/storage and host calls above
 * are substituted. No second copied-font or route algorithm. */
#include "text-video-owner.inc"

int main(void)
{
    static const unsigned offsets[8]={0,0x4000,0x8000,0xc000,0x2000,0x6000,0xa000,0xe000};
    static byte expected[8][256][32];
    mvdm_softpc_text_video copy,previous;
    unsigned bank,second,glyph,line,height;
    const mvdm_text_video_provider *provider=&mvdm_original_text_video_provider;
    MVDM_HOST_HOST_TEST_CHECK(!provider->copy(&copy));
    EGA_planes=mvdm_host_host_test_planes;now_width=80;now_height=50;
    for (bank=0;bank<8;++bank)
        for (glyph=0;glyph<256;++glyph)
            for (line=0;line<32;++line)
                mvdm_host_host_test_planes[FONT_BASE_ADDR+4*(offsets[bank]+32*glyph+line)]=(byte)(bank*31+glyph+line);
    /* Each height adds exactly one visible row. Unused rows stay zero. */
    for (height=1;height<=32;++height) {
        for (bank=0;bank<8;++bank)
            for (glyph=0;glyph<256;++glyph)
                expected[bank][glyph][height-1]=(byte)(bank*31+glyph+height-1);
        for (bank=0;bank<8;++bank) for (second=0;second<8;++second) {
            EGA_GRAPH.prim_font_index=bank;EGA_GRAPH.sec_font_index=second;
            EGA_GRAPH.attrib_font_select=bank!=second;PCDisplay.char_height=height;
            PCDisplay.cur_x=79;PCDisplay.cur_y=49;PCDisplay.PC_cursor_visible=1;
            PCDisplay.cursor_start=1;PCDisplay.cursor_height=2;
            PCDisplay.cursor_start1=5;PCDisplay.cursor_height1=3;
            memset(copy.style.fonts[1],0xcd,sizeof(copy.style.fonts[1]));
            MVDM_HOST_HOST_TEST_CHECK(provider->copy(&copy));
            MVDM_HOST_HOST_TEST_CHECK(copy.columns==80 && copy.rows==50 && copy.style.font_height==height);
            MVDM_HOST_HOST_TEST_CHECK(copy.style.attribute_font_select==(bank!=second) && copy.style.cursor_column==79 && copy.style.cursor_row==49);
            MVDM_HOST_HOST_TEST_CHECK(copy.style.cursor_visible && copy.style.cursor_start==1 && copy.style.cursor_height==2 &&
                copy.style.cursor_start1==5 && copy.style.cursor_height1==3);
            MVDM_HOST_HOST_TEST_CHECK(!memcmp(copy.style.fonts[0],expected[bank],sizeof(expected[bank])));
            MVDM_HOST_HOST_TEST_CHECK(!memcmp(copy.style.fonts[1],expected[second],sizeof(expected[second])));
        }
    }
    previous=copy;
    PCDisplay.display_disabled=1;MVDM_HOST_HOST_TEST_CHECK(!provider->copy(&copy));
    PCDisplay.display_disabled=0;PCDisplay.mode_change_required=1;
    MVDM_HOST_HOST_TEST_CHECK(!provider->copy(&copy));PCDisplay.mode_change_required=0;
    PCDisplay.char_height=33;MVDM_HOST_HOST_TEST_CHECK(!provider->copy(&copy));
    PCDisplay.char_height=0;MVDM_HOST_HOST_TEST_CHECK(!provider->copy(&copy));
    PCDisplay.char_height=8;EGA_GRAPH.prim_font_index=0;
    MVDM_HOST_HOST_TEST_CHECK(!memcmp(&copy,&previous,sizeof(copy)));
    EGA_GRAPH.sec_font_index=0;EGA_GRAPH.attrib_font_select=1;now_height=43;
    MVDM_HOST_HOST_TEST_CHECK(provider->copy(&copy) && copy.style.fonts[1][65][7]==72);
    mvdm_host_host_test_planes[FONT_BASE_ADDR+4*(32*65+7)]=0xa5;
    MVDM_HOST_HOST_TEST_CHECK(provider->copy(&copy));
    MVDM_HOST_HOST_TEST_CHECK(copy.rows==43 && copy.style.fonts[0][65][7]==0xa5 && copy.style.fonts[1][65][7]==0xa5);
    sc.ModeType=TEXT;sc.ScreenState=WINDOWED;ConsoleInitialised=TRUE;
    provider->palette();MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_palette_resolved==1);
    PCDisplay.mode_change_required=1;provider->palette();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_palette_resolved==1);PCDisplay.mode_change_required=0;
    sc.ModeType=GRAPHICS;provider->palette();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_palette_resolved==1);sc.ModeType=TEXT;
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_text_updates==1);
    EGA_GRAPH.DAC_mask=255;
    EGA_GRAPH.palette_ind[8]=8;
    DAC[0].red=63;DAC[8].green=32;DAC_data_bits=6;
    sc.ModeType=GRAPHICS;bg_col_mask=0x70;set_intensity(0);
    set_the_vlt();MVDM_HOST_HOST_TEST_CHECK(palette[0].peRed==252 && !palette[0].peGreen);
    bg_col_mask=0xf0;set_intensity(1);
    set_the_vlt();MVDM_HOST_HOST_TEST_CHECK(!palette[0].peRed && palette[0].peGreen==128);
    DAC_data_bits=8;DAC[8].green=199;DAC[0].blue=181;
    set_the_vlt();MVDM_HOST_HOST_TEST_CHECK(palette[0].peGreen==199 && mvdm_host_host_test_text_updates==1);
    sc.ModeType=TEXT;provider->palette();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_text_updates==2 && mvdm_host_host_test_text_palette[0].peBlue==181 && !mvdm_host_host_test_text_palette[0].peGreen);
    sc.ModeType=GRAPHICS;EGA_GRAPH.colour_256=1;
    set_the_vlt();MVDM_HOST_HOST_TEST_CHECK(palette[0].peBlue==181 && palette[8].peGreen==199);
    DAC_data_bits=6;DAC[8].green=32;DAC[0].blue=0;
    set_the_vlt();MVDM_HOST_HOST_TEST_CHECK(palette[0].peRed==252 && palette[8].peGreen==128);
    sc.ModeType=TEXT;EGA_GRAPH.colour_256=0;
    mvdm_host_host_test_requested_route=TRUE;
    MVDM_HOST_HOST_TEST_CHECK(original_text_video_sync_route() && mvdm_host_host_test_async_active);
    MVDM_HOST_HOST_TEST_CHECK(sc.ScreenState==FULLSCREEN && mvdm_host_host_test_refreshed==1 && mvdm_host_host_test_shaped==1);
    MVDM_HOST_HOST_TEST_CHECK(provider->local());
    mvdm_host_host_test_requested_route=FALSE;MVDM_HOST_HOST_TEST_CHECK(original_text_video_sync_route() && !mvdm_host_host_test_async_active);
    MVDM_HOST_HOST_TEST_CHECK(sc.ScreenState==WINDOWED && !provider->local());
    sc.ModeType=GRAPHICS;MVDM_HOST_HOST_TEST_CHECK(original_text_video_sync_route() && mvdm_host_host_test_async_active);
    sc.ModeType=TEXT;sc.ScreenState=STREAM_IO;mvdm_host_host_test_requested_route=TRUE;
    MVDM_HOST_HOST_TEST_CHECK(original_text_video_sync_route() && mvdm_host_host_test_stream_disabled==1 && mvdm_host_host_test_async_active);
    puts("PASS production copy/fonts/split cursor and Console/Window/graphics routes");
    return 0;
}
