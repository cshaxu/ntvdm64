#include "compat/include/mvdm_softpc_mouse_bridge.h"
#include <limits.h>

typedef mvdm_mouse_input_sample sample;
typedef mvdm_mouse_bridge bridge;
#define CAP MVDM_MOUSE_INPUT_CAPACITY

static int fits(LONGLONG n) { return n>=LONG_MIN && n<=LONG_MAX; }
int mvdm_mouse_input_push(mvdm_mouse_input *q,const sample *in)
{
    unsigned tail=(q->head+q->count)%CAP;
    if (q->count>16 && in->action==CONSOLE_MOUSE_MOVE) {
        sample *p=q->samples+(tail+CAP-1)%CAP;
        LONGLONG x=(LONGLONG)p->dx+in->dx,y=(LONGLONG)p->dy+in->dy;
        if (p->action==in->action && p->buttons==in->buttons &&
            p->width==in->width && p->height==in->height && fits(x) && fits(y)) {
            p->dx=(LONG)x; p->dy=(LONG)y; return 1;
        }
    }
    if(q->count==CAP)return 0;
    q->samples[tail]=*in;
    q->count++;
    return 1;
}
static LONG clip(LONG n){return n<SHRT_MIN?SHRT_MIN:n>SHRT_MAX?SHRT_MAX:n;}
SHORT mvdm_mouse_coordinate_delta(LONG pos,LONG delta) {return (SHORT)(clip(pos+delta)-pos);}
int mvdm_mouse_input_take(mvdm_mouse_input *q,sample *out)
{
    sample *p=q->samples+q->head;
    if(!q->count)return 0;
    *out=*p;
    p->dx-=(out->dx=clip(p->dx));
    p->dy-=(out->dy=clip(p->dy));
    if(!p->dx && !p->dy) {
        q->head=(q->head+1)%CAP; q->count--;
        q->delivered_buttons=p->buttons;
    }
    out->buttons=q->delivered_buttons;
    return 1;
}
int console_mouse_input_valid(const console_mouse_input *m)
{
    console_frame_mouse_input f={m->dx,m->dy,m->width,m->height,0,(BYTE)m->buttons,(BYTE)m->action};
    return console_frame_mouse_input_valid(&f);
}
DWORD mvdm_softpc_mouse_submit(bridge *s,const console_mouse_input *m)
{
    sample in={m->dx,m->dy,m->buttons,m->action,m->width,m->height};
    DWORD status=0;
    if(!console_mouse_input_valid(m))return ERROR_INVALID_DATA;
    if(!s || !s->services)return ERROR_INVALID_STATE;
    s->services->lock();
    if(s->submitted==(m->action==CONSOLE_MOUSE_ENTER))status=ERROR_INVALID_STATE;
    else if(!mvdm_mouse_input_push(&s->queue,&in))status=ERROR_BUFFER_OVERFLOW;
    else {
        s->submitted=m->action!=CONSOLE_MOUSE_LEAVE;
        s->services->interrupt();
    }
    s->services->unlock();
    return status;
}
DWORD mvdm_softpc_mouse_receive(const INPUT_RECORD *r)
{
    console_mouse_input m;
    if(!r || r->EventType!=CONSOLE_INPUT_RELATIVE_MOUSE)return ERROR_INVALID_DATA;
    memcpy(&m,&r->Event,sizeof m);
    return mvdm_softpc_mouse_submit(mvdm_softpc_mouse_current(),&m);
}
DWORD mvdm_softpc_mouse_capacity(bridge *s)
{
    unsigned n;
    if(!s)return CAP;
    s->services->lock();
    n=CAP-s->queue.count;
    if(!n && s->input_ready)ResetEvent(s->input_ready);
    s->services->unlock();
    return n;
}
int mvdm_softpc_mouse_pending(bridge *s){return s && s->queue.count;}
int mvdm_softpc_mouse_active(bridge *s){return s && s->active;}
int mvdm_softpc_mouse_route_active(void)
{
    bridge *s=mvdm_softpc_mouse_current();
    int active;
    if(!s)return 0;
    s->services->lock(); active=s->active; s->services->unlock();
    return active;
}
void mvdm_softpc_mouse_reset(bridge *s)
{
    if(s->input_ready && s->queue.count==CAP)SetEvent(s->input_ready);
    memset(&s->queue,0,sizeof(*s)-offsetof(bridge,queue));
}
void mvdm_softpc_mouse_cancel(bridge *s)
{
    if(!s)return;
    int held=s->submitted;
    mvdm_softpc_mouse_reset(s);
    s->active=s->submitted=held;
}
void mvdm_softpc_mouse_leave(bridge *s)
{
    s->active=s->rx=s->ry=s->width=s->height=0;
}
DWORD mvdm_softpc_mouse_prepare(bridge *s,LONG x,LONG y)
{
    if(!mvdm_softpc_mouse_pending(s))return 0;
    sample *p=&s->queue.samples[s->queue.head];
    if(!p->width || p->action!=CONSOLE_MOUSE_MOVE)return 0;
    if(x<=0 || y<=0)return ERROR_INVALID_DATA;
    LONGLONG a=(LONGLONG)x*p->dx+(s->width==p->width?s->rx:0);
    LONGLONG b=(LONGLONG)y*p->dy+(s->height==p->height?s->ry:0);
    if(!fits(a/p->width)||!fits(b/p->height))return ERROR_ARITHMETIC_OVERFLOW;
    s->width=p->width; s->height=p->height;
    s->rx=(LONG)(a%p->width); s->ry=(LONG)(b%p->height);
    p->dx=(LONG)(a/p->width); p->dy=(LONG)(b/p->height);
    p->width=p->height=0;
    return 0;
}
int mvdm_softpc_mouse_next(bridge *s,sample *out)
{
    if(!s)return 0;
    if(!mvdm_mouse_input_take(&s->queue,out)){
        *out=(sample){0,0,s->queue.delivered_buttons,CONSOLE_MOUSE_MOVE};
        return s->active;
    }
    if(out->action==CONSOLE_MOUSE_ENTER)s->active=1;
    if(s->input_ready && s->queue.count==CAP-1)SetEvent(s->input_ready);
    return 1;
}
