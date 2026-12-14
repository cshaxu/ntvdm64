#include "window_input_queue.h"

/* Run in the native Window input callback. GetKeyState observes this UI
 * thread's message-ordered keyboard state; sampling it later from the frontend
 * input/controller thread would observe a different queue. No library edit. */
static DWORD capture_keyboard_state(void)
{
    DWORD state = 0;
    if (GetKeyState(VK_LCONTROL) & 0x8000) state |= LEFT_CTRL_PRESSED;
    if (GetKeyState(VK_RCONTROL) & 0x8000) state |= RIGHT_CTRL_PRESSED;
    if (GetKeyState(VK_LMENU) & 0x8000) state |= LEFT_ALT_PRESSED;
    if (GetKeyState(VK_RMENU) & 0x8000) state |= RIGHT_ALT_PRESSED;
    if (GetKeyState(VK_SHIFT) & 0x8000) state |= SHIFT_PRESSED;
    if (GetKeyState(VK_CAPITAL) & 1) state |= CAPSLOCK_ON;
    if (GetKeyState(VK_NUMLOCK) & 1) state |= NUMLOCK_ON;
    if (GetKeyState(VK_SCROLL) & 1) state |= SCROLLLOCK_ON;
    return state;
}

void frontend_window_input_queue_create(frontend_window_input_queue *queue)
{
    ZeroMemory(queue, sizeof(*queue));
    InitializeSRWLock(&queue->lock);
}

enum { KEY_UP, KEY_DOWN, KEY_SUPPRESSED };

static BOOL admit(frontend_window_input_queue *queue,frontend_window_input *copied)
{
    kvm_input_event *event=&copied->event;
    if(queue->source_identity!=event->source_identity ||
        event->type==KVM_EVENT_INPUT_RESET || event->type==KVM_EVENT_SOURCE_RETIRED) {
        ZeroMemory(queue->keys,sizeof(queue->keys));
        queue->mouse_buttons=queue->suppressed_buttons=0;
        queue->source_identity=event->type==KVM_EVENT_SOURCE_RETIRED ? 0 : event->source_identity;
    }
    if(event->type==KVM_EVENT_MOUSE) {
        queue->mouse_buttons=event->data.mouse.buttons;
        if(queue->suspended) {
            queue->suppressed_buttons=queue->mouse_buttons;
            return FALSE;
        }
        /* A sent control ACK may overtake a posted motion batch. Use the UI
         * message time, not callback time. Discard ambiguous same-tick motion
         * but never discard a button transition. Compare ages across wrap. */
        if(queue->resumed && (event->data.mouse.delta_x || event->data.mouse.delta_y)) {
            ULONGLONG now=GetTickCount64();
            if((DWORD)now-(DWORD)GetMessageTime()>=now-queue->resumed)return FALSE;
            queue->resumed=0;
        }
        queue->suppressed_buttons&=queue->mouse_buttons;
        event->data.mouse.buttons&=~queue->suppressed_buttons;
        if(queue->keys[0x1d]==KEY_SUPPRESSED)copied->control_state&=~LEFT_CTRL_PRESSED;
        if(queue->keys[0x11d]==KEY_SUPPRESSED)copied->control_state&=~RIGHT_CTRL_PRESSED;
        if(queue->keys[0x38]==KEY_SUPPRESSED)copied->control_state&=~LEFT_ALT_PRESSED;
        if(queue->keys[0x138]==KEY_SUPPRESSED)copied->control_state&=~RIGHT_ALT_PRESSED;
        if((queue->keys[0x2a]==KEY_SUPPRESSED || queue->keys[0x36]==KEY_SUPPRESSED) &&
            queue->keys[0x2a]!=KEY_DOWN && queue->keys[0x36]!=KEY_DOWN)
            copied->control_state&=~SHIFT_PRESSED;
    } else if(event->type==KVM_EVENT_KEY) {
        unsigned scan=event->data.key.scan_code;
        if(scan && scan<=0xffu) {
            unsigned index=scan | ((event->data.key.flags&BASE_KEY_FLAG_EXTENDED) ? 0x100u : 0);
            BOOL suppressed=queue->suspended || queue->keys[index]==KEY_SUPPRESSED;
            queue->keys[index]=event->data.key.pressed ?
                (suppressed ? KEY_SUPPRESSED : KEY_DOWN) : KEY_UP;
            return !suppressed;
        }
        return !queue->suspended;
    } else if(event->type==KVM_EVENT_TEXT) return !queue->suspended;
    return TRUE;
}

lib_u64 frontend_window_input_queue_suspend(frontend_window_input_queue *queue,BOOL suspend)
{
    lib_u64 source;
    AcquireSRWLockExclusive(&queue->lock);
    if(suspend) {
        unsigned key;
        for(key=0;key<ARRAYSIZE(queue->keys);++key)
            if(queue->keys[key]==KEY_DOWN)queue->keys[key]=KEY_SUPPRESSED;
        queue->suppressed_buttons=queue->mouse_buttons;
    }
    if(!suspend && queue->suspended)queue->resumed=GetTickCount64();
    queue->suspended=suspend;
    source=queue->source_identity;
    ReleaseSRWLockExclusive(&queue->lock);
    return source;
}

static BOOL enqueue(frontend_window_input_queue *queue,frontend_window_input *copied,BOOL *queued)
{
    AcquireSRWLockExclusive(&queue->lock);
    *queued=admit(queue,copied);
    if(!*queued) {
        ReleaseSRWLockExclusive(&queue->lock);
        return TRUE;
    }
    if (queue->count == FRONTEND_WINDOW_INPUT_CAPACITY) {
        ReleaseSRWLockExclusive(&queue->lock);
        SetLastError(ERROR_BUFFER_OVERFLOW);
        return FALSE;
    }
    queue->events[(queue->head + queue->count) % FRONTEND_WINDOW_INPUT_CAPACITY] = *copied;
    ++queue->count;
    ReleaseSRWLockExclusive(&queue->lock);
    return TRUE;
}

BOOL frontend_window_input_queue_push(frontend_window_input_queue *queue,
    const kvm_input_event *event,BOOL *queued)
{
    frontend_window_input copied = {0};
    if (!event || !queued) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    copied.event = *event;
    /* The library handle is borrowed; only its stable identity crosses
     * this asynchronous boundary, including the final retirement event. */
    copied.event.source = NULL;
    if (event->type == KVM_EVENT_KEY || event->type == KVM_EVENT_TEXT || event->type == KVM_EVENT_MOUSE) {
        copied.control_state = capture_keyboard_state();
        copied.keyboard_layout = GetKeyboardLayout(0);
        copied.ui_thread_id = GetCurrentThreadId();
    }
    return enqueue(queue,&copied,queued);
}


BOOL frontend_window_input_queue_pop(frontend_window_input_queue *queue,
    frontend_window_input *event)
{
    if (!event) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    AcquireSRWLockExclusive(&queue->lock);
    if (!queue->count) {
        ReleaseSRWLockExclusive(&queue->lock);
        SetLastError(ERROR_NO_DATA);
        return FALSE;
    }
    *event = queue->events[queue->head];
    queue->head = (queue->head + 1) % FRONTEND_WINDOW_INPUT_CAPACITY;
    --queue->count;
    ReleaseSRWLockExclusive(&queue->lock);
    return TRUE;
}
