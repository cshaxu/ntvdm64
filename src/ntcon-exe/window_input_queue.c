#include "window_input_queue.h"

enum { UP, DOWN, BLOCKED };
void frontend_window_input_queue_create(frontend_window_input_queue *q)
{ *q=(frontend_window_input_queue){.lock=SRWLOCK_INIT}; }

/* A press spanning worker handoff stays muted through its matching break. */
lib_u64 frontend_window_input_queue_suspend(frontend_window_input_queue *q,BOOL pause)
{
    AcquireSRWLockExclusive(&q->lock);
    lib_u64 id=q->source;
    if(pause) {
        q->blocked=q->buttons;
        for(unsigned i=0;i<ARRAYSIZE(q->key);i++) if(q->key[i]) q->key[i]=BLOCKED;
    } else if(q->suspended) q->resumed=GetTickCount64();
    q->suspended=pause;
    ReleaseSRWLockExclusive(&q->lock);
    return id;
}

static DWORD sides(DWORD held,DWORD native,DWORD left)
{
    DWORD mask=left|(left>>1);
    return held&mask ? held&mask : native&mask ? native&mask : left;
}

static BOOL capture(frontend_window_input_queue *q,frontend_window_input *in)
{
    kvm_input_event *e=&in->event;
    BOOL reset=e->type==KVM_EVENT_INPUT_RESET || e->type==KVM_EVENT_SOURCE_RETIRED;
    if(reset || e->source_identity!=q->source) {
        ZeroMemory(q->key,sizeof q->key);
        q->blocked=q->buttons=0;
        q->source=e->type==KVM_EVENT_SOURCE_RETIRED ? 0 : e->source_identity;
    }
    if(reset) return TRUE;
    if(e->type==KVM_EVENT_KEY && e->data.key.scan_code && e->data.key.scan_code<256) {
        BYTE *key=&q->key[e->data.key.scan_code+((e->data.key.flags&BASE_KEY_FLAG_EXTENDED)?256:0)];
        BOOL mute=q->suspended || *key==BLOCKED;
        *key=!e->data.key.pressed ? UP : mute ? BLOCKED : DOWN;
        if(mute) return FALSE;
    }
    if(e->type==KVM_EVENT_MOUSE) {
        q->buttons=e->data.mouse.buttons;
        if(q->suspended) q->blocked=q->buttons;
        else if(q->resumed && (e->data.mouse.delta_x || e->data.mouse.delta_y)) {
            /* A sent ACK can overtake posted motion. Compare message ages across wrap. */
            ULONGLONG now=GetTickCount64();
            if((DWORD)now-(DWORD)GetMessageTime()>=now-q->resumed) return FALSE;
            q->resumed=0;
        }
        q->blocked&=q->buttons;
        e->data.mouse.buttons&=~q->blocked;
    }
    if(q->suspended) return FALSE;
    /* Console control bits in low-to-high order. Read on the UI thread. */
    static const BYTE vk[]={VK_RMENU,VK_LMENU,VK_RCONTROL,VK_LCONTROL,VK_SHIFT,VK_NUMLOCK,VK_SCROLL,VK_CAPITAL};
    static const WORD side[]={0x138,0x38,0x11d,0x1d};
    for(unsigned i=0;i<ARRAYSIZE(vk);i++) {
        if(i<4 && q->key[side[i]]==BLOCKED && e->type==KVM_EVENT_MOUSE) continue;
        if(GetKeyState(vk[i])&(i<5?0x8000:1)) in->control_state|=1u<<i;
    }
    if(e->type==KVM_EVENT_MOUSE && (q->key[0x2a]|q->key[0x36])==BLOCKED) in->control_state&=~SHIFT_PRESSED;
    if(e->type==KVM_EVENT_KEY) {
        /* Normalized synthetic chords own their modifiers. Use native sides
         * only when the key was already held on focus acquisition. */
        DWORD mods=e->data.key.modifiers,held=0,state=in->control_state;
        for(unsigned i=0;i<4;i++)if(q->key[side[i]]==DOWN)held|=1u<<i;
        in->control_state=state&(CAPSLOCK_ON|NUMLOCK_ON|SCROLLLOCK_ON);
        if(mods&BASE_KEY_MODIFIER_SHIFT)in->control_state|=SHIFT_PRESSED;
        if(mods&BASE_KEY_MODIFIER_CONTROL)in->control_state|=sides(held,state,LEFT_CTRL_PRESSED);
        if(mods&BASE_KEY_MODIFIER_ALT)in->control_state|=sides(held,state,LEFT_ALT_PRESSED);
    }
    in->keyboard_layout=GetKeyboardLayout(0);
    in->ui_thread_id=GetCurrentThreadId();
    return TRUE;
}
BOOL frontend_window_input_queue_push(frontend_window_input_queue *q,const kvm_input_event *e,BOOL *queued)
{
    if(!e || !queued) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    frontend_window_input item={*e};
    item.event.source=NULL;
    AcquireSRWLockExclusive(&q->lock);
    *queued=capture(q,&item);
    BOOL full=*queued && q->used==ARRAYSIZE(q->fifo);
    if(*queued && !full) q->fifo[(q->read+q->used++)%ARRAYSIZE(q->fifo)]=item;
    ReleaseSRWLockExclusive(&q->lock);
    if(full) SetLastError(ERROR_BUFFER_OVERFLOW);
    return !full;
}
BOOL frontend_window_input_queue_pop(frontend_window_input_queue *q,frontend_window_input *item)
{
    if(!item) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    AcquireSRWLockExclusive(&q->lock);
    BOOL found=q->used!=0;
    if(found) {
        *item=q->fifo[q->read++%ARRAYSIZE(q->fifo)];
        q->used--;
    }
    ReleaseSRWLockExclusive(&q->lock);
    if(!found) SetLastError(ERROR_NO_DATA);
    return found;
}
