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

static BOOL enqueue(frontend_window_input_queue *queue, const frontend_window_input *copied)
{
    AcquireSRWLockExclusive(&queue->lock);
    if (queue->closed || queue->count == FRONTEND_WINDOW_INPUT_CAPACITY) {
        DWORD error = queue->closed ? ERROR_OPERATION_ABORTED : ERROR_BUFFER_OVERFLOW;
        ReleaseSRWLockExclusive(&queue->lock);
        SetLastError(error);
        return FALSE;
    }
    queue->events[(queue->head + queue->count) % FRONTEND_WINDOW_INPUT_CAPACITY] = *copied;
    ++queue->count;
    ReleaseSRWLockExclusive(&queue->lock);
    return TRUE;
}

BOOL frontend_window_input_queue_push(frontend_window_input_queue *queue,
    const kvm_input_event *event)
{
    frontend_window_input copied = {0};
    if (!event) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    copied.event = *event;
    /* The library handle is borrowed; only its stable identity crosses
     * this asynchronous boundary, including the final retirement event. */
    copied.event.source = NULL;
    if (event->type == KVM_EVENT_KEY || event->type == KVM_EVENT_TEXT || event->type == KVM_EVENT_MOUSE) {
        copied.control_state = capture_keyboard_state();
        copied.keyboard_layout = GetKeyboardLayout(0);
        copied.ui_thread_id = GetCurrentThreadId();
    }
    return enqueue(queue, &copied);
}


BOOL frontend_window_input_queue_pop(frontend_window_input_queue *queue,
    frontend_window_input *event)
{
    if (!event) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    AcquireSRWLockExclusive(&queue->lock);
    if (!queue->count) {
        DWORD error = queue->closed ? ERROR_OPERATION_ABORTED : ERROR_NO_DATA;
        ReleaseSRWLockExclusive(&queue->lock);
        SetLastError(error);
        return FALSE;
    }
    *event = queue->events[queue->head];
    queue->head = (queue->head + 1) % FRONTEND_WINDOW_INPUT_CAPACITY;
    --queue->count;
    ReleaseSRWLockExclusive(&queue->lock);
    return TRUE;
}


void frontend_window_input_queue_close(frontend_window_input_queue *queue)
{
    AcquireSRWLockExclusive(&queue->lock);
    queue->closed = TRUE;
    ReleaseSRWLockExclusive(&queue->lock);
}
