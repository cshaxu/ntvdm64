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
static void *configured_adapter(int key)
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
static int ega_tick_delay,CursorResizeNeeded,changing;
static unsigned routes,paints,frames,configs,streams,shapes,errors,modes;
static unsigned mouse_delays, palette_changes;
static int palette_pending, mouse_delay, pending_at_apply;
static DWORD send_error;
static BOOL window_requested, async_on, frame_async;
static int NtvdmConsoleTextRequested(BOOL *value){++routes;*value=window_requested;return 1;}
static void disable_stream_io(void){sc.ScreenState=WINDOWED;}
static void nt_mark_screen_refresh(void){}
static void nt_cursor_size_changed(int x,int y){(void)x;(void)y;}
static BOOL NtvdmConsoleUpdateText(HPALETTE p)
{(void)p;++frames;frame_async=async_on;SetLastError(send_error);return !send_error;}
static BOOL NtvdmConsoleUpdateTextConfiguration(HPALETTE p)
{(void)p;++configs;SetLastError(send_error);return !send_error;}
static void DisplayErrorTerm(int n,DWORD e,const char *f,int l)
{(void)n;(void)e;(void)f;(void)l;++errors;}
static void stream_io_update(void){++streams;}
static int get_mode_change_required(void){return changing;}
static void set_mode_change_required(int value){changing=value;}
static int get_palette_change_required(void){return palette_pending;}
static void set_the_vlt(void){++palette_changes;}
static void DelayMouseEvents(int value){++mouse_delays;mouse_delay=value;}
static void make_cursor_change(void){++shapes;CursorResizeNeeded=0;}
static void paint(void){++paints;presentation_updated=TRUE;}
static struct {void (*calc_update)(void);} update_alg={paint};
static void choose_mode(void){++modes;pending_at_apply=changing;}
static void (*choose_display_mode)(void)=choose_mode;
static BOOL fail_async;
static unsigned rearms, pauses, undraws;
static BOOL ntvdm_console_video_async(BOOL active)
{
    async_on=active;
    if(active)++rearms;else ++pauses;
    return !fail_async;
}
#include "blocked_video_tick.inc"
static void mouse_pointer_route_changed(int active)
{
    if (!active && !paints) ++undraws;
}
static void final_paint(void)
{
    DWORD dw;
#define host_graphics_tick nt_graphics_tick
#include "video_handoff.inc"
#undef host_graphics_tick
    } /* close the non-stream branch at ResetConsoleState */
}
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void)
{
    unsigned case_index;
    video_adapter=(int)(INT_PTR)configured_adapter(C_GFX_ADAPTER);
    CHECK(video_adapter==VGA);
    presentation_updated=TRUE;CursorResizeNeeded=1;flush_count=TICKS_PER_FLUSH-1;
    CntrlHandlerState=CNTRL_VDMBLOCKED;
    nt_graphics_tick();
    CHECK(!routes && !paints && !frames && !shapes && !errors);
    CHECK(presentation_updated && CursorResizeNeeded && flush_count==TICKS_PER_FLUSH-1);
    changing=1;mode_change_now=1;nt_graphics_tick();
    CHECK(changing && mode_change_now==1 && !modes && !routes);
    changing=mode_change_now=0;
    CntrlHandlerState=0;nt_graphics_tick();
    CHECK(routes==1 && paints==1 && frames==1 && shapes==1 && !presentation_updated && !errors);
    sc.ScreenState=STREAM_IO;CntrlHandlerState=CNTRL_VDMBLOCKED;flush_count=1;
    nt_graphics_tick();CHECK(!configs && !streams && flush_count==1 && routes==1);
    CntrlHandlerState=0;nt_graphics_tick();CHECK(configs==1 && streams==1 && flush_count==0);
    /* Independent shell-count bits do not suspend rendering. */
    sc.ScreenState=0;CntrlHandlerState=3;flush_count=1;nt_graphics_tick();CHECK(frames==2);
    /* A real failure on an owned channel is still reported, never hidden. */
    send_error=ERROR_NOT_READY;flush_count=1;nt_graphics_tick();CHECK(errors==1 && frames==3);
    send_error=ERROR_BROKEN_PIPE;flush_count=1;nt_graphics_tick();CHECK(errors==2 && frames==4);
    /* Original handoff's final paint precedes setting the blocked bit. */
    send_error=0;CntrlHandlerState=0;presentation_updated=TRUE;publish_text_update();
    CHECK(frames==5 && !presentation_updated && errors==2);
    /* Mode selection alone must not consume the previous completed paint. */
    changing=1;mode_change_now=1;presentation_updated=TRUE;
    nt_graphics_tick();CHECK(!changing && presentation_updated && frames==5);
    /* BIOS CGA/MDA modes retain the VGA adapter. A forced alternate adapter
     * exercises XP repaint without the NT VGA frame transport. */
    for (video_adapter=MDA; video_adapter<=CGA; ++video_adapter) {
        flush_count=0;paints=frames=0;
        nt_graphics_tick();
        CHECK(!paints && !frames && presentation_updated && flush_count==1);
        nt_graphics_tick();
        CHECK(paints==1 && !frames && presentation_updated && !flush_count);
    }
    /* The original scheduler latches the delay, applies once while pending,
     * and resumes ordinary paint on the next complete flush interval. */
    video_adapter=VGA;changing=1;mode_change_now=0;flush_count=0;
    modes=paints=frames=0;
    nt_graphics_tick();
    CHECK(changing && mode_change_now==EGA_TICK_DELAY-1);
    CHECK(mouse_delays==1 && mouse_delay==MOUSE_DELAY && !modes && !paints);
    for(case_index=1;case_index<EGA_TICK_DELAY;++case_index)nt_graphics_tick();
    CHECK(modes==1 && pending_at_apply && !changing && !paints && !frames);
    palette_pending=1;CursorResizeNeeded=1;
    for(case_index=0;case_index<TICKS_PER_FLUSH;++case_index)nt_graphics_tick();
    CHECK(palette_changes==1 && !CursorResizeNeeded && paints==1 && frames==1 && modes==1);
    palette_pending=0;ConsoleNoUpdates=TRUE;paints=frames=0;presentation_updated=TRUE;
    for(case_index=0;case_index<TICKS_PER_FLUSH;++case_index)nt_graphics_tick();
    CHECK(!paints && frames==1);
    /* Fullscreen graphics must execute original repaint/gates, not merely
     * notify a publisher holding the previous DIB. Only software text needs a frame send. */
    for(case_index=0;case_index<6;++case_index){
        paints=frames=0;presentation_updated=FALSE;
        sc.ScreenState=FULLSCREEN;sc.ModeType=GRAPHICS;
        ConsoleInitialised=TRUE;ConsoleNoUpdates=FALSE;changing=0;
        if(case_index==1)ConsoleInitialised=FALSE;
        if(case_index==2)ConsoleNoUpdates=TRUE;
        if(case_index==3)changing=1;
        if(case_index==4)sc.ScreenState=WINDOWED;
        if(case_index==5)sc.ModeType=TEXT;
        nt_flush_screen();
        CHECK(paints==(unsigned)(case_index==0 || case_index==4 || case_index==5));
        CHECK(frames==(unsigned)(case_index==5));
    }
    CHECK(rearms==1);
    /* A clean flush must not send another copy of the previous text. */
    ConsoleNoUpdates=TRUE;flush_count=TICKS_PER_FLUSH-1;
    frames=0;nt_graphics_tick();CHECK(!frames && !presentation_updated);
    ConsoleNoUpdates=FALSE;
    sc.ScreenState=FULLSCREEN;
    fail_async=TRUE;errors=paints=frames=0;
    nt_flush_screen();
    CHECK(errors==1 && rearms==2 && !paints && !frames);
    fail_async=FALSE;
    ConsoleNoUpdates=TRUE;nt_flush_screen();
    ConsoleNoUpdates=FALSE;changing=1;nt_flush_screen();
    changing=0;ConsoleInitialised=FALSE;nt_flush_screen();
    CHECK(rearms==2 && !paints && !frames);
    ConsoleInitialised=TRUE;nt_flush_screen();
    CHECK(rearms==3 && paints==1 && frames==1);
    CntrlHandlerState=0;sc.ScreenState=WINDOWED;sc.ModeType=TEXT;
    window_requested=TRUE;pauses=rearms=0;
    paints=frames=errors=modes=0;changing=1;mode_change_now=0;
    final_paint();
    CHECK(rearms==EGA_TICK_DELAY && !frame_async);
    CHECK(pauses==1 && undraws==1 && modes==1 && !changing);
    CHECK(paints==1 && frames==1 && !errors);
    sc.ModeType=GRAPHICS;paints=0;final_paint();
    CHECK(pauses==2 && undraws==2 && paints==1 && frames==1);
    sc.ScreenState=STREAM_IO;paints=streams=0;final_paint();
    CHECK(pauses==2 && !async_on && undraws==3 && streams==1 && !paints && frames==1);
    sc.ScreenState=WINDOWED;sc.ModeType=TEXT;fail_async=TRUE;
    final_paint();CHECK(errors==1);
    puts("PASS handoff drains after mode settlement and before final text");
    puts("PASS original flush: graphics repaint, initialization/update/mode gates, windowed and text routes");
    puts("PASS blocked video tick: no transport, retained dirt/cursor/mode/stream state, resume, shell-count independence, final paint and real error propagation");
    return 0;
}
