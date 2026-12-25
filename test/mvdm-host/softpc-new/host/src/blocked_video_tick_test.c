/* The runner extracts the actual production functions on every build.
 * These stubs expose side effects; they do not replace the guarded logic. */
#include <windows.h>
#include <stdio.h>
#define CCPU 1
#define EGG 1
#undef TEXT
#define TEXT 0
#define GRAPHICS 1
#define FULLSCREEN 1
#define WINDOWED 0
#define ALL_ADAPT_VERBOSE 0
#define sub_note_trace0(a,b) ((void)0)
#define STREAM_IO 2
#include "video_adapters.inc"
enum { C_GFX_ADAPTER };
static void *mvdm_host_host_test_configured_adapter(int key)
{
    struct { int index; } selection, *values=&selection;
    switch (key) {
#include "video_selection.inc"
    }
    return NULL;
}
#define CNTRL_VDMBLOCKED 0x20000
#define EHS_FUNC_FAILED 1001
static ULONG CntrlHandlerState;
static struct { int ModeType;DWORD ScreenState;HPALETTE ColPalette; } sc;
static BOOL presentation_updated,ConsoleInitialised=TRUE,ConsoleNoUpdates;
static int flush_count,video_adapter=VGA,mode_change_now,update_vlt;
static int ega_tick_delay,CursorResizeNeeded,mvdm_host_host_test_changing;
static unsigned mvdm_host_host_test_routes,mvdm_host_host_test_paints,mvdm_host_host_test_frames,mvdm_host_host_test_configs,mvdm_host_host_test_streams,mvdm_host_host_test_shapes,mvdm_host_host_test_errors,mvdm_host_host_test_modes;
static unsigned mvdm_host_host_test_mouse_delays, mvdm_host_host_test_palette_changes;
static int mvdm_host_host_test_palette_pending, mvdm_host_host_test_mouse_delay, mvdm_host_host_test_pending_at_apply;
static DWORD mvdm_host_host_test_send_error;
static BOOL mvdm_host_host_test_window_requested, mvdm_host_host_test_async_on, mvdm_host_host_test_frame_async;
static int NtvdmConsoleTextRequested(BOOL *value){++mvdm_host_host_test_routes;*value=mvdm_host_host_test_window_requested;return 1;}
static void disable_stream_io(void){sc.ScreenState=WINDOWED;}
static void nt_mark_screen_refresh(void){}
static void nt_cursor_size_changed(int x,int y){(void)x;(void)y;}
static BOOL NtvdmConsoleUpdateText(HPALETTE p)
{(void)p;++mvdm_host_host_test_frames;mvdm_host_host_test_frame_async=mvdm_host_host_test_async_on;SetLastError(mvdm_host_host_test_send_error);return !mvdm_host_host_test_send_error;}
static BOOL NtvdmConsoleUpdateTextConfiguration(HPALETTE p)
{(void)p;++mvdm_host_host_test_configs;SetLastError(mvdm_host_host_test_send_error);return !mvdm_host_host_test_send_error;}
static void DisplayErrorTerm(int n,DWORD e,const char *f,int l)
{(void)n;(void)e;(void)f;(void)l;++mvdm_host_host_test_errors;}
static void stream_io_update(void){++mvdm_host_host_test_streams;}
static int get_mode_change_required(void){return mvdm_host_host_test_changing;}
static void set_mode_change_required(int value){mvdm_host_host_test_changing=value;}
static int get_palette_change_required(void){return mvdm_host_host_test_palette_pending;}
static void set_the_vlt(void){++mvdm_host_host_test_palette_changes;}
static void DelayMouseEvents(int value){++mvdm_host_host_test_mouse_delays;mvdm_host_host_test_mouse_delay=value;}
static void make_cursor_change(void){++mvdm_host_host_test_shapes;CursorResizeNeeded=0;}
static void mvdm_host_host_test_paint(void){++mvdm_host_host_test_paints;presentation_updated=TRUE;}
static struct {void (*calc_update)(void);} update_alg={mvdm_host_host_test_paint};
static void mvdm_host_host_test_choose_mode(void){++mvdm_host_host_test_modes;mvdm_host_host_test_pending_at_apply=mvdm_host_host_test_changing;}
static void (*choose_display_mode)(void)=mvdm_host_host_test_choose_mode;
static BOOL mvdm_host_host_test_fail_async;
static unsigned mvdm_host_host_test_rearms, mvdm_host_host_test_pauses, mvdm_host_host_test_undraws;
static BOOL ntvdm_console_video_async(BOOL active)
{
    mvdm_host_host_test_async_on=active;
    if(active)++mvdm_host_host_test_rearms;else ++mvdm_host_host_test_pauses;
    return !mvdm_host_host_test_fail_async;
}
#include "blocked_video_tick.inc"
static void mouse_pointer_route_changed(int active)
{
    if (!active && !mvdm_host_host_test_paints) ++mvdm_host_host_test_undraws;
}
static void mvdm_host_host_test_final_paint(void)
{
    DWORD dw;
#define host_graphics_tick nt_graphics_tick
#include "video_handoff.inc"
#undef host_graphics_tick
    } /* close the non-stream branch at ResetConsoleState */
}
#define MVDM_HOST_HOST_TEST_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void)
{
    unsigned mvdm_host_host_test_case_index;
    video_adapter=(int)(INT_PTR)mvdm_host_host_test_configured_adapter(C_GFX_ADAPTER);
    MVDM_HOST_HOST_TEST_CHECK(video_adapter==VGA);
    presentation_updated=TRUE;CursorResizeNeeded=1;
    CntrlHandlerState=CNTRL_VDMBLOCKED;
    nt_graphics_tick();
    MVDM_HOST_HOST_TEST_CHECK(!mvdm_host_host_test_routes && !mvdm_host_host_test_paints && !mvdm_host_host_test_frames && !mvdm_host_host_test_shapes && !mvdm_host_host_test_errors);
    MVDM_HOST_HOST_TEST_CHECK(presentation_updated && CursorResizeNeeded && !flush_count);
    mvdm_host_host_test_changing=1;mode_change_now=1;nt_graphics_tick();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_changing && mode_change_now==1 && !mvdm_host_host_test_modes && !mvdm_host_host_test_routes);
    mvdm_host_host_test_changing=mode_change_now=0;
    CntrlHandlerState=0;nt_graphics_tick();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_routes==1 && mvdm_host_host_test_paints==1 && mvdm_host_host_test_frames==1 && mvdm_host_host_test_shapes==1 && !presentation_updated && !mvdm_host_host_test_errors);
    sc.ScreenState=STREAM_IO;CntrlHandlerState=CNTRL_VDMBLOCKED;
    nt_graphics_tick();MVDM_HOST_HOST_TEST_CHECK(!mvdm_host_host_test_configs && !mvdm_host_host_test_streams && !flush_count && mvdm_host_host_test_routes==1);
    CntrlHandlerState=0;nt_graphics_tick();MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_configs==1 && mvdm_host_host_test_streams==1 && flush_count==0);
    /* Independent shell-count bits do not suspend rendering. */
    sc.ScreenState=0;CntrlHandlerState=3;nt_graphics_tick();MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_frames==2);
    /* A real failure on an owned channel is still reported, never hidden. */
    mvdm_host_host_test_send_error=ERROR_NOT_READY;nt_graphics_tick();MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_errors==1 && mvdm_host_host_test_frames==3);
    mvdm_host_host_test_send_error=ERROR_BROKEN_PIPE;nt_graphics_tick();MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_errors==2 && mvdm_host_host_test_frames==4);
    /* Original handoff's final paint precedes setting the blocked bit. */
    mvdm_host_host_test_send_error=0;CntrlHandlerState=0;presentation_updated=TRUE;publish_text_update();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_frames==5 && !presentation_updated && mvdm_host_host_test_errors==2);
    /* Mode selection alone must not consume the previous completed paint. */
    mvdm_host_host_test_changing=1;mode_change_now=1;presentation_updated=TRUE;
    nt_graphics_tick();MVDM_HOST_HOST_TEST_CHECK(!mvdm_host_host_test_changing && presentation_updated && mvdm_host_host_test_frames==5);
    /* BIOS CGA/MDA modes retain the VGA adapter. A forced alternate adapter
     * exercises XP repaint without the NT VGA frame transport. */
    for (video_adapter=MDA; video_adapter<=CGA; ++video_adapter) {
        flush_count=0;mvdm_host_host_test_paints=mvdm_host_host_test_frames=0;
        nt_graphics_tick();
        MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_paints==1 && !mvdm_host_host_test_frames && presentation_updated && !flush_count);
    }
    /* Consecutive eligible EGA and VGA ticks each service fresh damage. */
    for (mvdm_host_host_test_case_index=0;mvdm_host_host_test_case_index<2;++mvdm_host_host_test_case_index) {
        video_adapter=mvdm_host_host_test_case_index ? VGA : EGA;
        presentation_updated=FALSE;
        mvdm_host_host_test_paints=mvdm_host_host_test_frames=0;
        nt_graphics_tick();
        nt_graphics_tick();
        MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_paints==2 && mvdm_host_host_test_frames==2 && !flush_count);
    }
    /* The original scheduler latches the delay, applies once while pending,
     * and resumes ordinary paint on the next complete flush interval. */
    video_adapter=VGA;mvdm_host_host_test_changing=1;mode_change_now=0;flush_count=0;
    mvdm_host_host_test_modes=mvdm_host_host_test_paints=mvdm_host_host_test_frames=0;
    nt_graphics_tick();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_changing && mode_change_now==EGA_TICK_DELAY-1);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_mouse_delays==1 && mvdm_host_host_test_mouse_delay==MOUSE_DELAY && !mvdm_host_host_test_modes && !mvdm_host_host_test_paints);
    for(mvdm_host_host_test_case_index=1;mvdm_host_host_test_case_index<EGA_TICK_DELAY;++mvdm_host_host_test_case_index)nt_graphics_tick();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_modes==1 && mvdm_host_host_test_pending_at_apply && !mvdm_host_host_test_changing && !mvdm_host_host_test_paints && !mvdm_host_host_test_frames);
    mvdm_host_host_test_palette_pending=1;CursorResizeNeeded=1;
    nt_graphics_tick();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_palette_changes==1 && !CursorResizeNeeded && mvdm_host_host_test_paints==1 && mvdm_host_host_test_frames==1 && mvdm_host_host_test_modes==1);
    mvdm_host_host_test_palette_pending=0;ConsoleNoUpdates=TRUE;mvdm_host_host_test_paints=mvdm_host_host_test_frames=0;presentation_updated=TRUE;
    nt_graphics_tick();
    MVDM_HOST_HOST_TEST_CHECK(!mvdm_host_host_test_paints && mvdm_host_host_test_frames==1);
    /* Fullscreen graphics must execute original repaint/gates, not merely
     * notify a publisher holding the previous DIB. Only software text needs a frame send. */
    for(mvdm_host_host_test_case_index=0;mvdm_host_host_test_case_index<6;++mvdm_host_host_test_case_index){
        mvdm_host_host_test_paints=mvdm_host_host_test_frames=0;presentation_updated=FALSE;
        sc.ScreenState=FULLSCREEN;sc.ModeType=GRAPHICS;
        ConsoleInitialised=TRUE;ConsoleNoUpdates=FALSE;mvdm_host_host_test_changing=0;
        if(mvdm_host_host_test_case_index==1)ConsoleInitialised=FALSE;
        if(mvdm_host_host_test_case_index==2)ConsoleNoUpdates=TRUE;
        if(mvdm_host_host_test_case_index==3)mvdm_host_host_test_changing=1;
        if(mvdm_host_host_test_case_index==4)sc.ScreenState=WINDOWED;
        if(mvdm_host_host_test_case_index==5)sc.ModeType=TEXT;
        nt_flush_screen();
        MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_paints==(unsigned)(mvdm_host_host_test_case_index==0 || mvdm_host_host_test_case_index==4 || mvdm_host_host_test_case_index==5));
        MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_frames==(unsigned)(mvdm_host_host_test_case_index==5));
    }
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_rearms==1);
    /* A clean flush must not send another copy of the previous text. */
    ConsoleNoUpdates=TRUE;
    mvdm_host_host_test_frames=0;nt_graphics_tick();MVDM_HOST_HOST_TEST_CHECK(!mvdm_host_host_test_frames && !presentation_updated);
    ConsoleNoUpdates=FALSE;
    sc.ScreenState=FULLSCREEN;
    mvdm_host_host_test_fail_async=TRUE;mvdm_host_host_test_errors=mvdm_host_host_test_paints=mvdm_host_host_test_frames=0;
    nt_flush_screen();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_errors==1 && mvdm_host_host_test_rearms==2 && !mvdm_host_host_test_paints && !mvdm_host_host_test_frames);
    mvdm_host_host_test_fail_async=FALSE;
    ConsoleNoUpdates=TRUE;nt_flush_screen();
    ConsoleNoUpdates=FALSE;mvdm_host_host_test_changing=1;nt_flush_screen();
    mvdm_host_host_test_changing=0;ConsoleInitialised=FALSE;nt_flush_screen();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_rearms==2 && !mvdm_host_host_test_paints && !mvdm_host_host_test_frames);
    ConsoleInitialised=TRUE;nt_flush_screen();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_rearms==3 && mvdm_host_host_test_paints==1 && mvdm_host_host_test_frames==1);
    CntrlHandlerState=0;sc.ScreenState=WINDOWED;sc.ModeType=TEXT;
    mvdm_host_host_test_window_requested=TRUE;mvdm_host_host_test_pauses=mvdm_host_host_test_rearms=0;
    mvdm_host_host_test_paints=mvdm_host_host_test_frames=mvdm_host_host_test_errors=mvdm_host_host_test_modes=0;mvdm_host_host_test_changing=1;mode_change_now=0;
    mvdm_host_host_test_final_paint();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_rearms==EGA_TICK_DELAY && !mvdm_host_host_test_frame_async);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_pauses==1 && mvdm_host_host_test_undraws==1 && mvdm_host_host_test_modes==1 && !mvdm_host_host_test_changing);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_paints==1 && mvdm_host_host_test_frames==1 && !mvdm_host_host_test_errors);
    sc.ModeType=GRAPHICS;mvdm_host_host_test_paints=0;mvdm_host_host_test_final_paint();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_pauses==2 && mvdm_host_host_test_undraws==2 && mvdm_host_host_test_paints==1 && mvdm_host_host_test_frames==1);
    sc.ScreenState=STREAM_IO;mvdm_host_host_test_paints=mvdm_host_host_test_streams=0;mvdm_host_host_test_final_paint();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_pauses==2 && !mvdm_host_host_test_async_on && mvdm_host_host_test_undraws==3 && mvdm_host_host_test_streams==1 && !mvdm_host_host_test_paints && mvdm_host_host_test_frames==1);
    sc.ScreenState=WINDOWED;sc.ModeType=TEXT;mvdm_host_host_test_fail_async=TRUE;
    mvdm_host_host_test_final_paint();MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_errors==1);
    puts("PASS handoff drains after mode settlement and before final text");
    puts("PASS original flush: graphics repaint, initialization/update/mode gates, windowed and text routes");
    puts("PASS blocked video tick: no transport, retained dirt/cursor/mode/stream state, resume, shell-count independence, final paint and real error propagation");
    return 0;
}
