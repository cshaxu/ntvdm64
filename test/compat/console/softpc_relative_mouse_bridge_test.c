#include "compat/include/mvdm_softpc_mouse_bridge.h"
#include "compat/include/host_context.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#ifdef NDEBUG
#error This fixture requires assertions.
#endif

/* Boundary test only: IRQ notification/lock are observed, not emulated CPU
 * execution. Production keeps original VirtualX/Y and DoMouseInterrupt. */
unsigned short VirtualX=640,VirtualY=200;
static unsigned compat_console_test_locked,compat_console_test_notifications;
void host_ica_lock(void) { assert(!compat_console_test_locked);compat_console_test_locked=1; }
void host_ica_unlock(void) { assert(compat_console_test_locked);compat_console_test_locked=0; }
void DoMouseInterrupt(void) { assert(compat_console_test_locked);++compat_console_test_notifications; }

static void compat_console_test_submit(mvdm_mouse_bridge *s,unsigned action,int dx,int dy,unsigned buttons,
    unsigned width,unsigned height,DWORD expected)
{
    compat_console_mouse_input input={dx,dy,(uint16_t)width,(uint16_t)height,
        (uint16_t)buttons,(uint16_t)action};
    mvdm_mouse_bridge saved=*s;
    unsigned before=compat_console_test_notifications;
    assert(compat_console_softpc_mouse_submit(s,&input)==expected);
    assert(!compat_console_test_locked && compat_console_test_notifications==before+(expected==ERROR_SUCCESS));
    if(expected!=ERROR_SUCCESS)assert(!memcmp(s,&saved,sizeof(saved)));
}
static mvdm_mouse_input_sample compat_console_test_take(mvdm_mouse_bridge *s,unsigned action,int dx,int dy,unsigned buttons)
{
    mvdm_mouse_input_sample out;
    assert(!mvdm_softpc_mouse_prepare(s,VirtualX,VirtualY));
    assert(mvdm_softpc_mouse_next(s,&out));
    assert(out.action==action && out.dx==dx && out.dy==dy && out.buttons==buttons);
    return out;
}

static void compat_console_test_check_queue_carrier(void)
{
    compat_console_mouse_queue queue={0};
    mvdm_mouse_input_sample sample={70000,-70000,1,COMPAT_CONSOLE_MOUSE_MOVE},out;
    int64_t x=0,y=0;
    unsigned count=0,i;

    assert(compat_console_mouse_input_push(&queue,&sample));
    while(compat_console_mouse_input_take(&queue,&out)) {
        assert(out.dx>0 && out.dx<=SHRT_MAX && out.dy<0 && out.dy>=SHRT_MIN);
        x+=out.dx;y+=out.dy;++count;
        assert(out.buttons==(queue.count ? 0u : 1u));
    }
    assert(x==70000 && y==-70000 && count==3 && queue.delivered_buttons==1);
    sample.dx=INT_MIN;sample.dy=INT_MAX;sample.buttons=0;
    assert(compat_console_mouse_input_push(&queue,&sample));
    x=y=0;
    while(compat_console_mouse_input_take(&queue,&out)) { x+=out.dx;y+=out.dy; }
    assert(x==INT_MIN && y==INT_MAX && !queue.delivered_buttons);

    /* A long same-route burst retains all motion without delaying edges. */
    sample.dx=1;sample.dy=-1;
    for(i=0;i<1000;++i)assert(compat_console_mouse_input_push(&queue,&sample));
    assert(queue.count==17);
    sample.dx=sample.dy=0;sample.buttons=1;
    assert(compat_console_mouse_input_push(&queue,&sample));
    sample.buttons=0;assert(compat_console_mouse_input_push(&queue,&sample));
    sample.action=CONSOLE_MOUSE_LEAVE;assert(compat_console_mouse_input_push(&queue,&sample));
    sample.action=CONSOLE_MOUSE_ENTER;assert(compat_console_mouse_input_push(&queue,&sample));
    assert(queue.count==21);
    x=y=0;
    for(i=0;i<17;++i) {
        assert(compat_console_mouse_input_take(&queue,&out));
        assert(out.action==COMPAT_CONSOLE_MOUSE_MOVE && !out.buttons);
        x+=out.dx;y+=out.dy;
    }
    assert(x==1000 && y==-1000);
    assert(compat_console_mouse_input_take(&queue,&out) && out.buttons==1);
    assert(compat_console_mouse_input_take(&queue,&out) && !out.buttons);
    assert(compat_console_mouse_input_take(&queue,&out) && out.action==CONSOLE_MOUSE_LEAVE);
    assert(compat_console_mouse_input_take(&queue,&out) && out.action==CONSOLE_MOUSE_ENTER);
    assert(!compat_console_mouse_input_take(&queue,&out));
    puts("PASS queue carrier: exact signed displacement and bounded burden before ordered edges");
}

int main(void)
{
    mvdm_mouse_bridge s={0},other={0};
    static const compat_console_mouse_services services={host_ica_lock,host_ica_unlock,DoMouseInterrupt};
    compat_host_context first={0},second={0};
    mvdm_mouse_input_sample out;
    unsigned i;
    assert(mvdm_mouse_coordinate_delta(10,-3)==-3);
    assert(mvdm_mouse_coordinate_delta(SHRT_MAX-1,INT_MAX)==1);
    assert(mvdm_mouse_coordinate_delta(SHRT_MIN+1,INT_MIN)==-1);
    compat_console_test_check_queue_carrier();
    s.services=other.services=&services;
    compat_console_softpc_mouse_reset(&s);
    assert(s.services==&services);
    /* Actual B binding, not an outer session accessor or a mock getter. */
    assert(!mvdm_softpc_mouse_current());
    assert(COMPAT_WORKER_HOST_CONTEXT_BIND(&first));
    assert(!mvdm_softpc_mouse_current());
    first.mouse=&s;
    assert(mvdm_softpc_mouse_current()==&s);
    assert(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&first));
    second.mouse=&other;
    assert(COMPAT_WORKER_HOST_CONTEXT_BIND(&second));
    assert(mvdm_softpc_mouse_current()==&other);
    second.mouse=NULL;
    assert(!mvdm_softpc_mouse_current());
    assert(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&second));
    assert(COMPAT_WORKER_HOST_CONTEXT_BIND(&first));
    assert(mvdm_softpc_mouse_current()==&s);
    first.mouse=NULL;
    assert(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&first));
    assert(!mvdm_softpc_mouse_current());
    assert(!mvdm_softpc_mouse_pending(&s) && !s.active);
    assert(!mvdm_softpc_mouse_next(&s,&out));
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,1,0,0,640,400,ERROR_INVALID_STATE);
    compat_console_test_submit(&s,CONSOLE_MOUSE_ENTER,0,0,0,640,400,ERROR_SUCCESS);
    compat_console_test_submit(&s,CONSOLE_MOUSE_ENTER,0,0,0,640,400,ERROR_INVALID_STATE);
    compat_console_test_take(&s,CONSOLE_MOUSE_ENTER,0,0,0);
    assert(s.active);
    /* Two half-unit movements retain their remainder, with no fake press. */
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,1,0,640,400,ERROR_SUCCESS);
    compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,0,0);
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,1,1,640,400,ERROR_SUCCESS);
    compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,1,1);
    compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,0,1); /* Idle poll preserves held state. */
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,-1,0,640,400,ERROR_SUCCESS);
    compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,0,0);
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,-1,0,640,400,ERROR_SUCCESS);
    compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,-1,0);
    /* Mode-13 raster width 320 maps to original virtual width 640. */
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,3,2,2,320,200,ERROR_SUCCESS);
    compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,6,2,2);
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,INT_MAX,0,0,1,200,ERROR_SUCCESS);
    assert(mvdm_softpc_mouse_prepare(&s,640,200)==ERROR_ARITHMETIC_OVERFLOW);
    mvdm_softpc_mouse_cancel(&s);
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,0,4,320,200,ERROR_INVALID_DATA);
    VirtualY=0;
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,0,0,320,200,ERROR_SUCCESS);
    assert(mvdm_softpc_mouse_prepare(&s,640,0)==ERROR_INVALID_DATA);
    mvdm_softpc_mouse_cancel(&s);
    VirtualY=200;
    /* Retiring an old route must not cancel an already accepted new route. */
    compat_console_test_submit(&s,CONSOLE_MOUSE_LEAVE,0,0,0,0,0,ERROR_SUCCESS);
    compat_console_test_submit(&s,CONSOLE_MOUSE_ENTER,0,0,0,640,400,ERROR_SUCCESS);
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,7,2,1,640,400,ERROR_SUCCESS);
    compat_console_test_take(&s,CONSOLE_MOUSE_LEAVE,0,0,0);
    assert(s.active);
    mvdm_softpc_mouse_leave(&s);
    assert(!s.active && mvdm_softpc_mouse_pending(&s));
    compat_console_test_take(&s,CONSOLE_MOUSE_ENTER,0,0,0);
    compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,7,1,1);
    assert(s.active && !mvdm_softpc_mouse_pending(&s));
    assert(!other.active && !mvdm_softpc_mouse_pending(&other));
    /* Full-queue failure cannot change producer ownership or remainder. */
    for(i=0;i<COMPAT_CONSOLE_MOUSE_INPUT_CAPACITY;++i) {
        assert(compat_console_softpc_mouse_capacity(&s)==COMPAT_CONSOLE_MOUSE_INPUT_CAPACITY-i && !compat_console_test_locked);
        compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,1,i&1,640,400,ERROR_SUCCESS);
    }
    assert(!compat_console_softpc_mouse_capacity(&s) && !compat_console_test_locked);
    compat_console_test_submit(&s,CONSOLE_MOUSE_LEAVE,0,0,0,0,0,ERROR_BUFFER_OVERFLOW);
    for(i=0;i<COMPAT_CONSOLE_MOUSE_INPUT_CAPACITY;++i)
        compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,(int)(i&1),i&1);
    compat_console_test_submit(&s,CONSOLE_MOUSE_LEAVE,0,0,0,0,0,ERROR_SUCCESS);
    compat_console_test_take(&s,CONSOLE_MOUSE_LEAVE,0,0,0);mvdm_softpc_mouse_leave(&s);
    assert(!mvdm_softpc_mouse_next(&s,&out));
    compat_console_test_submit(&s,CONSOLE_MOUSE_ENTER,0,0,0,640,400,ERROR_SUCCESS);
    mvdm_softpc_mouse_cancel(&s);
    assert(s.submitted && s.active && !s.queue.count);
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,2,0,0,640,400,ERROR_SUCCESS);
    compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,2,0,0);
    compat_console_test_submit(&s,CONSOLE_MOUSE_LEAVE,0,0,0,0,0,ERROR_SUCCESS);
    mvdm_softpc_mouse_cancel(&s);
    assert(!memcmp(&s,&other,sizeof(s)));
    /* Borrow the existing input-watch wake, with no additional event/thread.
     * Large movement fragments do not free a slot; cancellation does. */
    s.input_ready=CreateEventW(NULL,TRUE,TRUE,NULL);
    assert(s.input_ready);
    for(i=0;i<COMPAT_CONSOLE_MOUSE_INPUT_CAPACITY;++i) {
        mvdm_mouse_input_sample sample={0};
        sample.action=COMPAT_CONSOLE_MOUSE_MOVE;sample.buttons=i&1;
        sample.dx=i ? 0 : 40000;
        assert(compat_console_mouse_input_push(&s.queue,&sample));
    }
    assert(!compat_console_softpc_mouse_capacity(&s));
    assert(WaitForSingleObject(s.input_ready,0)==WAIT_TIMEOUT);
    compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,SHRT_MAX,0,0);
    assert(!compat_console_softpc_mouse_capacity(&s));
    assert(WaitForSingleObject(s.input_ready,0)==WAIT_TIMEOUT);
    compat_console_test_take(&s,COMPAT_CONSOLE_MOUSE_MOVE,40000-SHRT_MAX,0,0);
    assert(compat_console_softpc_mouse_capacity(&s)==1);
    assert(WaitForSingleObject(s.input_ready,0)==WAIT_OBJECT_0);
    {
        mvdm_mouse_input_sample sample={0};
        sample.action=CONSOLE_MOUSE_LEAVE;
        assert(compat_console_mouse_input_push(&s.queue,&sample));
    }
    assert(!compat_console_softpc_mouse_capacity(&s));
    assert(WaitForSingleObject(s.input_ready,0)==WAIT_TIMEOUT);
    mvdm_softpc_mouse_cancel(&s);
    assert(compat_console_softpc_mouse_capacity(&s)==COMPAT_CONSOLE_MOUSE_INPUT_CAPACITY);
    assert(WaitForSingleObject(s.input_ready,0)==WAIT_OBJECT_0);
    {
        HANDLE ready=s.input_ready;
        compat_console_softpc_mouse_reset(&s);
        assert(s.input_ready==ready && !s.queue.count && !s.active && !s.submitted);
        CloseHandle(ready);s.input_ready=NULL;
    }
    /* Geometry is selected at consumption, not from another VM's host cache. */
    compat_console_test_submit(&s,CONSOLE_MOUSE_ENTER,0,0,0,640,480,ERROR_SUCCESS);
    assert(!mvdm_softpc_mouse_prepare(&s,640,480));
    assert(mvdm_softpc_mouse_next(&s,&out));
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,0,120,0,640,480,ERROR_SUCCESS);
    assert(s.queue.samples[s.queue.head].dy==120);
    assert(!mvdm_softpc_mouse_prepare(&s,640,480));
    assert(mvdm_softpc_mouse_next(&s,&out) && out.dy==120);
    /* A scaled fragment is never scaled again, even after an instance switch. */
    compat_console_test_submit(&s,COMPAT_CONSOLE_MOUSE_MOVE,20000,0,1,320,480,ERROR_SUCCESS);
    assert(!mvdm_softpc_mouse_prepare(&s,640,480));
    assert(mvdm_softpc_mouse_next(&s,&out) && out.dx==SHRT_MAX && !out.buttons);
    assert(!mvdm_softpc_mouse_prepare(&s,320,200));
    assert(mvdm_softpc_mouse_next(&s,&out) && out.dx==40000-SHRT_MAX && out.buttons==1);
    compat_console_softpc_mouse_reset(&s);
    puts("PASS pressure wake: full reset, partial delivery blocked, freed slot and cancellation signalled, handoff retains borrowed handle");
    puts("PASS relative bridge: scale/remainders, buttons, rapid re-entry, atomic rejection, independent state, cancellation; mocked ICA/IRQ only");
    return 0;
}
