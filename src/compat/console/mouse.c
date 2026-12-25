#include "compat/include/mvdm_softpc_mouse_bridge.h"
#include <limits.h>
typedef mvdm_mouse_bridge compat_console_mouse;
typedef mvdm_mouse_input_sample compat_console_motion;
enum { COMPAT_CONSOLE_SLOTS=COMPAT_CONSOLE_MOUSE_INPUT_CAPACITY };
static int compat_console_in_range(LONGLONG value){return value==(LONG)value;}
static LONG compat_console_limit(LONGLONG value){return (LONG)max(SHRT_MIN,min(value,SHRT_MAX));}
SHORT mvdm_mouse_coordinate_delta(LONG current,LONG amount){return (SHORT)(compat_console_limit((LONGLONG)current+amount)-current);}
int compat_console_mouse_input_push(compat_console_mouse_queue *queue,const compat_console_motion *event){
    unsigned index=(queue->count+queue->head)%COMPAT_CONSOLE_SLOTS;
    if(event->action==COMPAT_CONSOLE_MOUSE_MOVE && queue->count>16){
        compat_console_motion *last=&queue->samples[index?index-1:COMPAT_CONSOLE_SLOTS-1];
        if(last->action==COMPAT_CONSOLE_MOUSE_MOVE && last->buttons==event->buttons &&
           event->width==last->width && event->height==last->height){
            LONGLONG dx=(LONGLONG)event->dx+last->dx,dy=(LONGLONG)event->dy+last->dy;
            if(compat_console_in_range(dx) && compat_console_in_range(dy)){last->dx=(LONG)dx;last->dy=(LONG)dy;return 1;}
        }
    }
    if(queue->count==COMPAT_CONSOLE_SLOTS)return 0;
    queue->samples[index]=*event;queue->count++;
    return 1;
}
int compat_console_mouse_input_take(compat_console_mouse_queue *queue,compat_console_motion *event){
    if(!queue->count)return 0;
    compat_console_motion *first=&queue->samples[queue->head];
    *event=*first;
    event->dx=compat_console_limit(first->dx);event->dy=compat_console_limit(first->dy);
    first->dx-=event->dx;first->dy-=event->dy;
    if(first->dx || first->dy)event->buttons=queue->delivered_buttons;
    else{
        queue->delivered_buttons=first->buttons;
        queue->count--;queue->head=(queue->head+1)%COMPAT_CONSOLE_SLOTS;
    }
    return 1;
}
int compat_console_mouse_input_valid(const compat_console_mouse_input *event){
    if(event->buttons>3 || event->action>CONSOLE_MOUSE_LEAVE)return 0;
    compat_console_frame_mouse_input wire={event->dx,event->dy,event->width,event->height,0,(BYTE)event->buttons,(BYTE)event->action};
    return compat_console_frame_mouse_input_valid(&wire);
}
DWORD compat_console_softpc_mouse_submit(compat_console_mouse *m,const compat_console_mouse_input *event){
    if(!compat_console_mouse_input_valid(event))return ERROR_INVALID_DATA;
    if(!m || !m->services)return ERROR_INVALID_STATE;
    compat_console_motion next={event->dx,event->dy,event->buttons,event->action,event->width,event->height};
    m->services->lock();
    DWORD rc=m->submitted==(next.action==CONSOLE_MOUSE_ENTER)?ERROR_INVALID_STATE:
        compat_console_mouse_input_push(&m->queue,&next)?0:ERROR_BUFFER_OVERFLOW;
    if(!rc){m->submitted=next.action!=CONSOLE_MOUSE_LEAVE;m->services->interrupt();}
    m->services->unlock();
    return rc;
}
DWORD mvdm_softpc_mouse_receive(const INPUT_RECORD *record){
    if(!record || record->EventType!=CONSOLE_INPUT_RELATIVE_MOUSE)return ERROR_INVALID_DATA;
    compat_console_mouse_input event;
    memcpy(&event,&record->Event,sizeof event);
    event.buttons&=3;
    if(event.action==COMPAT_CONSOLE_MOUSE_WHEEL)return 0;
    if(event.action==COMPAT_CONSOLE_MOUSE_DOUBLE)event.action=COMPAT_CONSOLE_MOUSE_MOVE;
    return compat_console_softpc_mouse_submit(mvdm_softpc_mouse_current(),&event);
}
DWORD compat_console_softpc_mouse_capacity(compat_console_mouse *m){
    if(!m)return COMPAT_CONSOLE_SLOTS;
    m->services->lock();
    DWORD available=COMPAT_CONSOLE_SLOTS-m->queue.count;
    if(!available && m->input_ready)ResetEvent(m->input_ready);
    m->services->unlock();
    return available;
}
int mvdm_softpc_mouse_pending(compat_console_mouse *m){return m && m->queue.count!=0;}
int mvdm_softpc_mouse_route_active(void){
    compat_console_mouse *m=mvdm_softpc_mouse_current();
    if(!m)return 0;
    m->services->lock();
    int active=m->active;
    m->services->unlock();
    return active;
}
void mvdm_softpc_mouse_leave(compat_console_mouse *m){m->active=0;m->rx=m->ry=0;m->width=m->height=0;}
void compat_console_softpc_mouse_reset(compat_console_mouse *m){
    if(m->queue.count==COMPAT_CONSOLE_SLOTS && m->input_ready)SetEvent(m->input_ready);
    ZeroMemory(&m->queue,sizeof m->queue);
    m->submitted=0;mvdm_softpc_mouse_leave(m);
}
void mvdm_softpc_mouse_cancel(compat_console_mouse *m){
    if(m){
        int entered=m->submitted;
        compat_console_softpc_mouse_reset(m);
        m->submitted=m->active=entered;
    }
}
DWORD mvdm_softpc_mouse_prepare(compat_console_mouse *m,LONG width,LONG height){
    if(!mvdm_softpc_mouse_pending(m))return 0;
    compat_console_motion *next=m->queue.samples+m->queue.head;
    if(next->action!=COMPAT_CONSOLE_MOUSE_MOVE || !next->width)return 0;
    if(width<1 || height<1)return ERROR_INVALID_DATA;
    LONGLONG x=(LONGLONG)next->dx*width,y=(LONGLONG)next->dy*height;
    if(m->width==next->width)x+=m->rx;
    if(m->height==next->height)y+=m->ry;
    if(!compat_console_in_range(x/next->width) || !compat_console_in_range(y/next->height))return ERROR_ARITHMETIC_OVERFLOW;
    m->width=next->width;m->height=next->height;
    m->rx=(LONG)(x%m->width);m->ry=(LONG)(y%m->height);
    *next=(compat_console_motion){(LONG)(x/m->width),(LONG)(y/m->height),next->buttons,next->action};
    return 0;
}
int mvdm_softpc_mouse_next(compat_console_mouse *m,compat_console_motion *event){
    if(!m)return 0;
    if(compat_console_mouse_input_take(&m->queue,event)){
        if(event->action==CONSOLE_MOUSE_ENTER)m->active=1;
        if(m->queue.count+1==COMPAT_CONSOLE_SLOTS && m->input_ready)SetEvent(m->input_ready);
        return 1;
    }
    *event=(compat_console_motion){.action=COMPAT_CONSOLE_MOUSE_MOVE,.buttons=m->queue.delivered_buttons};
    return m->active;
}
