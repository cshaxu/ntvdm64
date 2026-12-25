/* Production adapter + bridge/queue + unchanged original coordinate bodies.
 * Guest memory, cursor painting and ICA/IRQ are mocks, not guest acceptance. */
#include <windows.h>
#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <sas.h>
#include <mouse_io.h>
#include <nt_mouse.h>
#include <conapi.h>
#include <nt_graph.h>
#include <nt_uis.h>
#include <host_rrr.h>
#include "compat/include/mvdm_softpc_mouse_guest.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef NDEBUG
#error This fixture requires assertions.
#endif

word VirtualX=640,VirtualY=200;
IU8 Currently_emulated_video_mode=3;
MOUSE_STATUS os_pointer_data;
static MM_INSTANCE_DATA mvdm_host_host_test_mouse_instance;
static MM_INSTANCE_DATA *mvdm_host_host_test_mouse_instance_ptr=&mvdm_host_host_test_mouse_instance;
MM_INSTANCE_DATA_HANDLE mm_handle=&mvdm_host_host_test_mouse_instance_ptr;
SCREEN_DESCRIPTION sc;
BOOL bPointerOff;
static short m2pX,m2pY;
static BOOL bFunctionZeroReset,bFunctionFour,bPointerInSamePlace;
static int old_x=100,old_y=50;
static IS16 newF4x,newF4y;
static struct { BOOL bF7,bF8; IS16 xmin,xmax,ymin,ymax; } confine;
static half_word mvdm_host_host_test_bios_mode=3,mvdm_host_host_test_rows=24;
static unsigned mvdm_host_host_test_locked,mvdm_host_host_test_interrupts,mvdm_host_host_test_queries;
static mvdm_mouse_bridge mvdm_host_host_test_bridge;
half_word c_sas_hw_at(sys_addr address)
{
    if(address==0x449)return mvdm_host_host_test_bios_mode;
    if(address==0x484)return mvdm_host_host_test_rows;
    assert(!"unexpected guest-memory read");return 0;
}
void host_ica_lock(void) { assert(!mvdm_host_host_test_locked);++mvdm_host_host_test_queries;mvdm_host_host_test_locked=1; }
void host_ica_unlock(void) { assert(mvdm_host_host_test_locked);mvdm_host_host_test_locked=0; }
void DoMouseInterrupt(void) { assert(mvdm_host_host_test_locked);++mvdm_host_host_test_interrupts; }
static int mvdm_host_host_test_draws,mvdm_host_host_test_hides;
static MOUSE_POINT mvdm_host_host_test_shown;
static void cursor_display(void) { ++mvdm_host_host_test_draws;mvdm_host_host_test_shown=cursor_status.position; }
static void cursor_undisplay(void) { ++mvdm_host_host_test_hides; }
mvdm_mouse_bridge *mvdm_softpc_mouse_current(void) { return &mvdm_host_host_test_bridge; }
int DisplayErrorTerm(int error,DWORD os_error,char *file,int line)
{ (void)error;(void)os_error;(void)file;(void)line;abort(); }
#include "original_mouse_guest_algorithms.h"

static void mvdm_host_host_test_receive(unsigned action,int dx,int dy,unsigned buttons)
{
    INPUT_RECORD record={0};
    compat_console_mouse_input input={dx,dy,640,200,(uint16_t)buttons,(uint16_t)action};
    if(action==CONSOLE_MOUSE_LEAVE)input.width=input.height=0;
    record.EventType=CONSOLE_INPUT_RELATIVE_MOUSE;
    memcpy(&record.Event,&input,sizeof(input));
    assert(mvdm_softpc_mouse_receive(&record)==ERROR_SUCCESS);
}
int main(void)
{
    MOUSE_VECTOR counter={0};
    static const compat_console_mouse_services services={host_ica_lock,host_ica_unlock,DoMouseInterrupt};
    mvdm_host_host_test_bridge.services=&services;
    {
        static const DWORD modes[]={WINDOWED,FULLSCREEN,STREAM_IO};
        unsigned mode,flags;
        for(mode=0;mode<sizeof(modes)/sizeof(modes[0]);++mode) for(flags=0;flags<16;++flags) {
            BOOL active=flags&1,hidden=(flags>>1)&1,reset=(flags>>2)&1,position=(flags>>3)&1;
            BOOL accept=active || (modes[mode]==WINDOWED && hidden);
            mvdm_host_host_test_bridge.active=active;sc.ScreenState=modes[mode];bPointerOff=hidden;
            bFunctionZeroReset=reset;bFunctionFour=position;newF4x=44;newF4y=31;
            mvdm_host_host_test_queries=0;
            mouse_set_position(80,40);
            assert(!mvdm_host_host_test_locked && mvdm_host_host_test_queries==1);
            assert(bFunctionZeroReset==(active?FALSE:reset) && bFunctionFour==(accept?TRUE:position));
            assert(newF4x==(accept?80:44) && newF4y==(accept?40:31));
        }
        mvdm_host_host_test_bridge.active=FALSE;sc.ScreenState=0;bPointerOff=FALSE;
        bFunctionZeroReset=bFunctionFour=FALSE;newF4x=newF4y=0;
    }
    { INPUT_RECORD invalid={0};
      assert(mvdm_softpc_mouse_receive(&invalid)==ERROR_INVALID_DATA); }
    current_video_mode=3;
    cursor_flag=MOUSE_CURSOR_DISPLAYED;
    virtual_screen.bottom_right.x=640;virtual_screen.bottom_right.y=200;
    cursor_status.position.x=100;cursor_status.position.y=50;
#define MVDM_HOST_HOST_TEST_APPLY() mvdm_softpc_mouse_apply(&cursor_status,&counter)
    assert(!MVDM_HOST_HOST_TEST_APPLY());
    assert(old_x==100 && old_y==50 && !bPointerInSamePlace && !bFunctionFour && !bFunctionZeroReset);
    assert(!mvdm_softpc_mouse_route_active() && !mvdm_host_host_test_locked);
    mvdm_host_host_test_receive(CONSOLE_MOUSE_ENTER,0,0,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==100 && old_y==50 && bPointerInSamePlace);
    assert(mvdm_host_host_test_draws==1 && mvdm_host_host_test_shown.x==100 && mvdm_host_host_test_shown.y==50 && cursor_status.position.x==100);
    assert(mvdm_softpc_mouse_route_active() && !mvdm_host_host_test_locked);
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,7,9,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==107 && old_y==59 && !bPointerInSamePlace);
    assert(counter.x==7 && counter.y==9 && !os_pointer_data.button_l);
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,0,0,1);
    assert(MVDM_HOST_HOST_TEST_APPLY() && bPointerInSamePlace && os_pointer_data.button_l==1);
    assert(MVDM_HOST_HOST_TEST_APPLY() && bPointerInSamePlace && os_pointer_data.button_l==1);
    bFunctionFour=TRUE;newF4x=80;newF4y=40;
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,3,2,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && !bFunctionFour && old_x==83 && old_y==42 && !os_pointer_data.button_l);
    bFunctionZeroReset=TRUE;
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,7,9,2);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==326 && old_y==108 && os_pointer_data.button_r==1);
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,SHRT_MAX,SHRT_MAX,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==639 && old_y==199 && counter.x==SHRT_MAX);
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,SHRT_MIN,SHRT_MIN,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==0 && old_y==0 && counter.x==SHRT_MIN);
    mvdm_host_host_test_receive(CONSOLE_MOUSE_LEAVE,0,0,0);
    mvdm_host_host_test_receive(CONSOLE_MOUSE_ENTER,0,0,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && !mvdm_host_host_test_bridge.active);
    assert(mvdm_host_host_test_hides==1);
    assert(!mvdm_softpc_mouse_route_active() && !mvdm_host_host_test_locked);
    assert(MVDM_HOST_HOST_TEST_APPLY() && mvdm_host_host_test_bridge.active);
    assert(mvdm_host_host_test_interrupts==9 && !mvdm_host_host_test_locked);
    mvdm_host_host_test_receive(CONSOLE_MOUSE_LEAVE,0,0,0);
    assert(MVDM_HOST_HOST_TEST_APPLY());
    mvdm_softpc_mouse_cancel(&mvdm_host_host_test_bridge);assert(!MVDM_HOST_HOST_TEST_APPLY());
    /* A queued ENTER must respect pending INT33 position and reset. */
    bFunctionFour=TRUE;newF4x=80;newF4y=40;
    cursor_status.position.x=240;cursor_status.position.y=88;
    mvdm_host_host_test_receive(CONSOLE_MOUSE_ENTER,0,0,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==80 && old_y==40 && !bFunctionFour);
    assert(mvdm_host_host_test_shown.x==80 && mvdm_host_host_test_shown.y==40 && cursor_status.position.y==40);
    mvdm_host_host_test_receive(CONSOLE_MOUSE_LEAVE,0,0,0);assert(MVDM_HOST_HOST_TEST_APPLY());
    bFunctionZeroReset=TRUE;
    mvdm_host_host_test_receive(CONSOLE_MOUSE_ENTER,0,0,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==319 && old_y==99 && !bFunctionZeroReset && !bFunctionFour);
    assert(mvdm_host_host_test_shown.x==319 && mvdm_host_host_test_shown.y==99 && cursor_status.position.x==319);
    mvdm_host_host_test_receive(CONSOLE_MOUSE_LEAVE,0,0,0);assert(MVDM_HOST_HOST_TEST_APPLY());
    /* Guest INT33/4 before Window selection updates base state without an IRQ. */
    cursor_status.position.x=240;cursor_status.position.y=88;old_x=12;old_y=16;
    mvdm_host_host_test_receive(CONSOLE_MOUSE_ENTER,0,0,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==240 && old_y==88);
    assert(mvdm_host_host_test_shown.x==240 && mvdm_host_host_test_shown.y==88 && cursor_status.position.y==88);
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,4,2,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==244 && old_y==90);
    mvdm_host_host_test_receive(CONSOLE_MOUSE_LEAVE,0,0,0);assert(MVDM_HOST_HOST_TEST_APPLY());
    confine.bF7=confine.bF8=TRUE;
    confine.xmin=16;confine.xmax=127;confine.ymin=96;confine.ymax=175;
    mvdm_host_host_test_receive(CONSOLE_MOUSE_ENTER,0,0,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && mvdm_host_host_test_shown.x==127 && mvdm_host_host_test_shown.y==96);
    assert(old_x==127 && old_y==96 && !counter.x && !counter.y);
    confine.bF7=confine.bF8=FALSE;
    mvdm_host_host_test_receive(CONSOLE_MOUSE_LEAVE,0,0,0);assert(MVDM_HOST_HOST_TEST_APPLY());
    cursor_flag=-1;
    { int previous=mvdm_host_host_test_draws;
      mvdm_host_host_test_receive(CONSOLE_MOUSE_ENTER,0,0,0);
      assert(MVDM_HOST_HOST_TEST_APPLY() && mvdm_host_host_test_draws==previous && bPointerInSamePlace); }
    /* The last INT33 request wins even when no IRQ separates the calls. */
    mouse_set_position(80,40);
    confine.bF7=confine.bF8=TRUE;
    mouse_reset();
    assert(!confine.bF7 && !confine.bF8);
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,3,5,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==322 && old_y==104);
    mouse_reset();
    mouse_set_position(80,40);
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,3,5,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_x==83 && old_y==45);
    mvdm_softpc_mouse_cancel(&mvdm_host_host_test_bridge);
    /* Video 7 mode 67h is represented as 1bh in the BIOS data area. */
    mvdm_host_host_test_bios_mode=0x1b;Currently_emulated_video_mode=3;VirtualY=200;
    current_video_mode=0x67;virtual_screen.bottom_right.y=480;
    bFunctionFour=TRUE;newF4x=0;newF4y=0;
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,0,1000,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_y==479);
    mvdm_softpc_mouse_cancel(&mvdm_host_host_test_bridge);
    /* Host video cache is irrelevant: selected instance owns graphics bounds. */
    Currently_emulated_video_mode=0x12;
    bFunctionFour=TRUE;newF4x=0;newF4y=0;
    mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,0,1000,0);
    assert(MVDM_HOST_HOST_TEST_APPLY() && old_y==479);
    mvdm_softpc_mouse_cancel(&mvdm_host_host_test_bridge);
    /* A windowed DOS IRQ must not lend its 200-line bounds to the desktop. */
    {
        static MM_INSTANCE_DATA dos;
        mouse_set_position(270,394);
        mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,0,0,0);
        assert(MVDM_HOST_HOST_TEST_APPLY() && cursor_status.position.y==394);
        mvdm_host_host_test_mouse_instance_ptr=&dos;
        mvdm_host_host_test_bios_mode=3;current_video_mode=3;
        virtual_screen.bottom_right.x=640;virtual_screen.bottom_right.y=200;
        /* Reset must use this VM's 640x200 bounds even with stale mode 62h globals. */
        VirtualX=800;VirtualY=600;
        mouse_reset();
        assert(MVDM_HOST_HOST_TEST_APPLY() && cursor_status.position.x==319 && cursor_status.position.y==99);
        cursor_status.position.x=128;cursor_status.position.y=72;
        mvdm_host_host_test_receive(COMPAT_CONSOLE_MOUSE_MOVE,1,0,0);
        assert(MVDM_HOST_HOST_TEST_APPLY() && cursor_status.position.x==129 && cursor_status.position.y==72);
        mvdm_host_host_test_mouse_instance_ptr=&mvdm_host_host_test_mouse_instance;
        mvdm_host_host_test_bios_mode=0x1b;
        assert(MVDM_HOST_HOST_TEST_APPLY() && cursor_status.position.x==270 && cursor_status.position.y==394);
        assert(!counter.x && !counter.y);
        mvdm_softpc_mouse_cancel(&mvdm_host_host_test_bridge);
    }
    puts("PASS production mouse adapter: copied ingress, original coordinates, reset/position, idle buttons, overflow, release/re-entry; memory/IRQ mocked, real route callback, paint mocked");
    return 0;
}
