#include "compat/include/mvdm_softpc_mouse_bridge.h"
#include <limits.h>
typedef mvdm_mouse_bridge Mouse;
typedef mvdm_mouse_input_sample Motion;
enum { slots=MVDM_MOUSE_INPUT_CAPACITY };
static int in_range(LONGLONG value){return value==(LONG)value;}
static LONG limit(LONGLONG value){return (LONG)max(SHRT_MIN,min(value,SHRT_MAX));}
SHORT mvdm_mouse_coordinate_delta(LONG current,LONG amount){return (SHORT)(limit((LONGLONG)current+amount)-current);}
int mvdm_mouse_input_push(mvdm_mouse_input *queue,const Motion *event){
    unsigned index=(queue->count+queue->head)%slots;
    if(event->action==CONSOLE_MOUSE_MOVE && queue->count>16){
        Motion *last=&queue->samples[index?index-1:slots-1];
        if(last->action==CONSOLE_MOUSE_MOVE && last->buttons==event->buttons &&
           event->width==last->width && event->height==last->height){
            LONGLONG dx=(LONGLONG)event->dx+last->dx,dy=(LONGLONG)event->dy+last->dy;
            if(in_range(dx) && in_range(dy)){last->dx=(LONG)dx;last->dy=(LONG)dy;return 1;}
        }
    }
    if(queue->count==slots)return 0;
    queue->samples[index]=*event;queue->count++;
    return 1;
}
int mvdm_mouse_input_take(mvdm_mouse_input *queue,Motion *event){
    if(!queue->count)return 0;
    Motion *first=&queue->samples[queue->head];
    *event=*first;
    event->dx=limit(first->dx);event->dy=limit(first->dy);
    first->dx-=event->dx;first->dy-=event->dy;
    if(first->dx || first->dy)event->buttons=queue->delivered_buttons;
    else{
        queue->delivered_buttons=first->buttons;
        queue->count--;queue->head=(queue->head+1)%slots;
    }
    return 1;
}
int console_mouse_input_valid(const console_mouse_input *event){
    if(event->buttons>3 || event->action>CONSOLE_MOUSE_LEAVE)return 0;
    console_frame_mouse_input wire={event->dx,event->dy,event->width,event->height,0,(BYTE)event->buttons,(BYTE)event->action};
    return console_frame_mouse_input_valid(&wire);
}
DWORD mvdm_softpc_mouse_submit(Mouse *m,const console_mouse_input *event){
    if(!console_mouse_input_valid(event))return ERROR_INVALID_DATA;
    if(!m || !m->services)return ERROR_INVALID_STATE;
    Motion next={event->dx,event->dy,event->buttons,event->action,event->width,event->height};
    m->services->lock();
    DWORD rc=m->submitted==(next.action==CONSOLE_MOUSE_ENTER)?ERROR_INVALID_STATE:
        mvdm_mouse_input_push(&m->queue,&next)?0:ERROR_BUFFER_OVERFLOW;
    if(!rc){m->submitted=next.action!=CONSOLE_MOUSE_LEAVE;m->services->interrupt();}
    m->services->unlock();
    return rc;
}
DWORD mvdm_softpc_mouse_receive(const INPUT_RECORD *record){
    if(!record || record->EventType!=CONSOLE_INPUT_RELATIVE_MOUSE)return ERROR_INVALID_DATA;
    console_mouse_input event;
    memcpy(&event,&record->Event,sizeof event);
    event.buttons&=3;
    if(event.action==CONSOLE_MOUSE_WHEEL)return 0;
    if(event.action==CONSOLE_MOUSE_DOUBLE)event.action=CONSOLE_MOUSE_MOVE;
    return mvdm_softpc_mouse_submit(mvdm_softpc_mouse_current(),&event);
}
DWORD mvdm_softpc_mouse_capacity(Mouse *m){
    if(!m)return slots;
    m->services->lock();
    DWORD available=slots-m->queue.count;
    if(!available && m->input_ready)ResetEvent(m->input_ready);
    m->services->unlock();
    return available;
}
int mvdm_softpc_mouse_pending(Mouse *m){return m && m->queue.count!=0;}
int mvdm_softpc_mouse_route_active(void){
    Mouse *m=mvdm_softpc_mouse_current();
    if(!m)return 0;
    m->services->lock();
    int active=m->active;
    m->services->unlock();
    return active;
}
void mvdm_softpc_mouse_leave(Mouse *m){m->active=0;m->rx=m->ry=0;m->width=m->height=0;}
void mvdm_softpc_mouse_reset(Mouse *m){
    if(m->queue.count==slots && m->input_ready)SetEvent(m->input_ready);
    ZeroMemory(&m->queue,sizeof m->queue);
    m->submitted=0;mvdm_softpc_mouse_leave(m);
}
void mvdm_softpc_mouse_cancel(Mouse *m){
    if(m){
        int entered=m->submitted;
        mvdm_softpc_mouse_reset(m);
        m->submitted=m->active=entered;
    }
}
DWORD mvdm_softpc_mouse_prepare(Mouse *m,LONG width,LONG height){
    if(!mvdm_softpc_mouse_pending(m))return 0;
    Motion *next=m->queue.samples+m->queue.head;
    if(next->action!=CONSOLE_MOUSE_MOVE || !next->width)return 0;
    if(width<1 || height<1)return ERROR_INVALID_DATA;
    LONGLONG x=(LONGLONG)next->dx*width,y=(LONGLONG)next->dy*height;
    if(m->width==next->width)x+=m->rx;
    if(m->height==next->height)y+=m->ry;
    if(!in_range(x/next->width) || !in_range(y/next->height))return ERROR_ARITHMETIC_OVERFLOW;
    m->width=next->width;m->height=next->height;
    m->rx=(LONG)(x%m->width);m->ry=(LONG)(y%m->height);
    *next=(Motion){(LONG)(x/m->width),(LONG)(y/m->height),next->buttons,next->action};
    return 0;
}
int mvdm_softpc_mouse_next(Mouse *m,Motion *event){
    if(!m)return 0;
    if(mvdm_mouse_input_take(&m->queue,event)){
        if(event->action==CONSOLE_MOUSE_ENTER)m->active=1;
        if(m->queue.count+1==slots && m->input_ready)SetEvent(m->input_ready);
        return 1;
    }
    *event=(Motion){.action=CONSOLE_MOUSE_MOVE,.buttons=m->queue.delivered_buttons};
    return m->active;
}
