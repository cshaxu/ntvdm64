/* Current tick body with controlled service boundaries, not actual rendering. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define EGG 1
#define TRUE 1
#define FALSE 0
#define CNTRL_VDMBLOCKED 1
#define STREAM_IO 2
#define EGA 3
#define VGA 4
#define EHS_FUNC_FAILED 1
static int CntrlHandlerState,flush_count,mode_change_now,ega_tick_delay;
static int video_adapter,update_vlt,ConsoleInitialised,ConsoleNoUpdates,CursorResizeNeeded;
static struct { int ScreenState,ColPalette; } sc;
static int pending,palette,inject_request,pending_at_apply;
static unsigned routes,mouse,applies,calc,published,stream,config,vlt,cursor,checks;
static int mvdm_softpc_text_video_sync_route(void) { ++routes;return 1; }
static void DisplayErrorTerm(int a,int b,const char*c,int d) { (void)a;(void)b;(void)c;(void)d;abort(); }
static int GetLastError(void) { return 0; }
static void stream_io_update(void) { ++stream; }
static int NtvdmConsoleUpdateTextConfiguration(int value) { (void)value;++config;return 1; }
static int get_mode_change_required(void) { return pending; }
static void set_mode_change_required(int value) { pending=value; }
static void DelayMouseEvents(int value) { if(value!=MOUSE_DELAY)abort();++mouse; }
static int get_palette_change_required(void) { return palette; }
static void set_the_vlt(void) { ++vlt; }
static void make_cursor_change(void) { ++cursor; }
static void publish_text_update(void) { ++published; }
static void calculate(void) { ++calc; }
static struct { void (*calc_update)(void); } update_alg={calculate};
static int apply(void) { ++applies;pending_at_apply=pending;if(inject_request)pending=1;return 1; }
static int (*choose_display_mode)(void)=apply;
#include "graphics_tick_exact.h"
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"line%u: %s\n",__LINE__,#x);return 1; } } while(0)
static void reset(void) {
    CntrlHandlerState=flush_count=mode_change_now=ega_tick_delay=0;
    update_vlt=ConsoleNoUpdates=CursorResizeNeeded=0;ConsoleInitialised=1;
    video_adapter=VGA;sc.ScreenState=sc.ColPalette=0;
    pending=palette=inject_request=pending_at_apply=0;
    routes=mouse=applies=calc=published=stream=config=vlt=cursor=0;
}
int main(void) {
    unsigned i;
    reset();pending=1;CntrlHandlerState=CNTRL_VDMBLOCKED;nt_graphics_tick();
    CHECK(routes==0 && pending && applies==0);
    CntrlHandlerState=0;nt_graphics_tick();
    CHECK(pending && mode_change_now==EGA_TICK_DELAY-1 && mouse==1 && applies==0 && calc==0);
    for(i=1;i<EGA_TICK_DELAY;++i)nt_graphics_tick();
    CHECK(applies==1 && pending_at_apply && !pending && calc==0 && published==0);
    for(i=0;i<TICKS_PER_FLUSH;++i)nt_graphics_tick();
    CHECK(calc==1 && published==1 && applies==1 && flush_count==0);
    reset();pending=1;inject_request=1;
    for(i=0;i<EGA_TICK_DELAY;++i)nt_graphics_tick();
    CHECK(applies==1 && pending_at_apply && !pending);
    /* Controlled callback injection demonstrates clear-after-apply behavior;
     * it does not prove a real producer can reenter this call chain. */
    reset();sc.ScreenState=STREAM_IO;
    for(i=0;i<TICKS_PER_FLUSH;++i)nt_graphics_tick();
    CHECK(stream==1 && config==1 && calc==0 && published==0 && applies==0);
    reset();video_adapter=0;update_vlt=1;
    for(i=0;i<TICKS_PER_FLUSH;++i)nt_graphics_tick();
    CHECK(vlt==1 && calc==1 && published==1 && applies==0);
    reset();palette=1;CursorResizeNeeded=1;
    for(i=0;i<TICKS_PER_FLUSH;++i)nt_graphics_tick();
    CHECK(vlt==1 && cursor==1 && calc==1 && published==1);
    reset();ConsoleNoUpdates=1;
    for(i=0;i<TICKS_PER_FLUSH;++i)nt_graphics_tick();
    CHECK(calc==0 && published==1);
    printf("GRAPHICS_TICK_PASS checks=%u original_body=1 pending_during_apply=1 injected_request_cleared=1 real_reentry_proven=0 delay=%u flush=%u\n",checks,EGA_TICK_DELAY,TICKS_PER_FLUSH);
    return 0;
}
