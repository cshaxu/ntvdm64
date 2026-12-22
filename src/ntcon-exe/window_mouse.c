#include "window_mouse.h"

DWORD frontend_window_mouse_geometry(frontend_window_mouse *m,unsigned w,unsigned h)
{
    if(!m || w-1>=UINT16_MAX || h-1>=UINT16_MAX) return ERROR_INVALID_PARAMETER;
    m->width=(uint16_t)w;
    m->height=(uint16_t)h;
    return 0;
}

/* Publish ENTER and its first motion together. A failed sink owns neither. */
static DWORD emit(frontend_window_mouse *m,int action,const frontend_window_input *in,
    frontend_mouse_sink send,void *context)
{
    INPUT_RECORD batch[2]={0};
    console_frame_mouse_input p={0};
    BOOL leave=action==CONSOLE_MOUSE_LEAVE;
    unsigned n=0;
    if(!m || !send) return ERROR_INVALID_PARAMETER;
    if(!leave && (!m->width || !m->height)) return ERROR_NOT_READY;
    if(!leave) {
        p.width=m->width;
        p.height=m->height;
        if(in) p.control=in->control_state&511;
        if(!m->active) {
            p.action=CONSOLE_MOUSE_ENTER;
            batch[n].EventType=CONSOLE_INPUT_FRAME_MOUSE;
            memcpy(&batch[n++].Event,&p,sizeof p);
        }
    }
    if(leave ? m->active : action==CONSOLE_MOUSE_MOVE) {
        p.action=(uint8_t)action;
        if(in && in->event.type==KVM_EVENT_MOUSE) {
            p.dx=in->event.data.mouse.delta_x;
            p.dy=in->event.data.mouse.delta_y;
            p.buttons=(uint8_t)in->event.data.mouse.buttons;
        }
        batch[n].EventType=CONSOLE_INPUT_FRAME_MOUSE;
        memcpy(&batch[n++].Event,&p,sizeof p);
    }
    if(!n) return 0;
    DWORD error=send(context,batch,n);
    if(error) return error;
    m->active=!leave;
    m->source=in ? in->event.source_identity : 0;
    m->buttons=p.buttons;
    return 0;
}
DWORD frontend_window_mouse_enter(frontend_window_mouse *m,frontend_mouse_sink send,void *ctx)
{ return emit(m,CONSOLE_MOUSE_ENTER,NULL,send,ctx); }
DWORD frontend_window_mouse_leave(frontend_window_mouse *m,frontend_mouse_sink send,void *ctx)
{ return emit(m,CONSOLE_MOUSE_LEAVE,NULL,send,ctx); }
DWORD frontend_window_mouse_dispatch(frontend_window_mouse *m,const frontend_window_input *in,
    frontend_mouse_sink send,void *ctx)
{
    if(!m || !in || !send) return ERROR_INVALID_PARAMETER;
    const kvm_input_event *e=&in->event;
    if(e->type!=KVM_EVENT_MOUSE && e->type!=KVM_EVENT_INPUT_RESET && e->type!=KVM_EVENT_SOURCE_RETIRED) return 0;
    if(!e->source_identity || (m->source && e->source_identity!=m->source)) return ERROR_INVALID_STATE;
    if(e->type==KVM_EVENT_SOURCE_RETIRED) return frontend_window_mouse_leave(m,send,ctx);
    if(e->type==KVM_EVENT_INPUT_RESET) {
        if(!m->buttons) return 0;
    } else if(!e->data.mouse.relative || e->data.mouse.buttons>3 || e->data.mouse.wheel_x || e->data.mouse.wheel_y)
        return ERROR_NOT_SUPPORTED;
    return emit(m,CONSOLE_MOUSE_MOVE,in,send,ctx);
}
