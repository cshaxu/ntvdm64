#include "compat/vm/mvdm_vm_io_interface.h"
#include "compat/vm/mvdm_vm_continuation_store_interface.h"
#include "compat/vm/mvdm_vm_text_interface.h"
#include "compat/vm/mvdm_vm_notification_interface.h"
#include "compat/vm/mvdm_vm_bridge_interface.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/vm/mvdm_vm_wake_interface.h"
#include "compat/vm/mvdm_vm_application_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vm_fixture.h"

extern compat_guest_memory_cpu_access compat_vm_test_cpu;
extern HANDLE compat_vm_test_owner, compat_vm_test_completion_gate, compat_vm_test_completion_thread;
extern int compat_vm_test_depth;
static LONG compat_vm_test_assertions;
#define COMPAT_VM_TEST_CHECK(x) do { InterlockedIncrement(&compat_vm_test_assertions); if (!(x)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
static unsigned compat_vm_test_original_bop_calls;
static uint32_t compat_vm_test_eax, compat_vm_test_ecx, compat_vm_test_edx, compat_vm_test_esi, compat_vm_test_ebx, compat_vm_test_cpu_cpl;
static int32_t compat_vm_test_cpu_pe, compat_vm_test_cpu_vm, compat_vm_test_cpu_carry;
static void compat_vm_test_virtual_device_trap(void) { ++compat_vm_test_original_bop_calls; }
static void compat_vm_test_illegal_bop(void) { abort(); }
static unsigned compat_vm_test_operation(void) { return 14; }
static void (*compat_vm_test_bios[256])(void);
static ULONG compat_vm_test_get_edx(void) { return compat_vm_test_edx; }
static ULONG compat_vm_test_get_esi(void) { return compat_vm_test_esi; }
static ULONG compat_vm_test_get_ebx(void) { return compat_vm_test_ebx; }
static uint32_t compat_vm_test_get_cpl(void) { return compat_vm_test_cpu_cpl; }
static int32_t compat_vm_test_get_pe(void) { return compat_vm_test_cpu_pe; }
static int32_t compat_vm_test_get_vm(void) { return compat_vm_test_cpu_vm; }
static void compat_vm_test_set_eax(ULONG value) { compat_vm_test_eax = value; }
static void compat_vm_test_set_ebx(ULONG value) { compat_vm_test_ebx = value; }
static void compat_vm_test_set_edx(ULONG value) { compat_vm_test_edx = value; }
static void compat_vm_test_set_esi(ULONG value) { compat_vm_test_esi = value; }
static void compat_vm_test_set_cf(int32_t value) { compat_vm_test_cpu_carry = value; }

compat_vm_rundown *compat_worker_exit_rundown;
HANDLE compat_vm_test_reset_failure;
/* Ingress selection/capture has its own tests; these isolate notification. */
DWORD compat_vm_ingress_register(uint32_t callback)
{ return callback ? ERROR_SUCCESS : ERROR_NOT_READY; }
void compat_vm_ingress_reset(void) {}
DWORD compat_vm_command_admit(uint32_t vm, uint32_t address, uint32_t bytes, uint64_t *token)
{ (void)vm; (void)address; (void)bytes; *token = 0; return ERROR_INVALID_DATA; }
typedef struct {
    HANDLE resume;
    compat_vm_continuation *request;
    DWORD error;
} compat_vm_test_completion_context;
static DWORD WINAPI compat_vm_test_complete_after_retirement(void *argument)
{
    compat_vm_test_completion_context *context = argument;
    const compat_vm_completion result = {0, 37, 0};
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(context->resume, INFINITE) == WAIT_OBJECT_0);
    context->error = compat_vm_continuation_complete(context->request, &result);
    compat_vm_continuation_release(context->request);
    return 0;
}
typedef struct compat_vm_test_io_wait_context {
    HANDLE ready;
    compat_vm_continuation *request;
    uint64_t ticket;
    DWORD error;
} compat_vm_test_io_wait_context;
static DWORD WINAPI compat_vm_test_finish_guest_io(void *argument)
{
    compat_vm_test_io_wait_context *context = argument;
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(context->ready, INFINITE) == WAIT_OBJECT_0);
    context->error = compat_vm_continuation_finish_io(context->request,
        context->ticket, 0);
    return 0;
}
typedef struct compat_vm_test_application_context {
    compat_vm_continuation *request;
    HANDLE cancellation[4];
    compat_vm_text *text;
    compat_vm_io *io;
    DWORD error;
    BOOL implicit;
    compat_console_io_request final_operation;
} compat_vm_test_application_context;
static DWORD WINAPI compat_vm_test_apply_from_channel(void *argument)
{
    compat_vm_test_application_context *context = argument;
    compat_console_io_request request = {0};
    compat_console_io_reply reply = {0};
    request.operation = context->implicit ? COMPAT_CONSOLE_IO_CURSOR_POSITION : COMPAT_CONSOLE_IO_PUBLICATION_END;
    if (context->implicit) request.state.x = 1;
    if (context->final_operation.operation) request = context->final_operation;
    /* The registry fixture verifies the channel reply and non-terminal status. */
    context->error = compat_vm_io_dispatch(context->io, context->cancellation, &request, &reply);
    if (!context->error) context->error = reply.error;
    COMPAT_VM_TEST_CHECK((reply.result != 0) == !context->error && !reply.bytes);
    return 0;
}
static BOOL compat_vm_test_input_matches(compat_vm_io *io, BOOL pending)
{
    compat_vm_input *input = compat_vm_io_input(io);
    AcquireSRWLockShared(&input->lock);
    BOOL match = (input->count != 0) == pending &&
        WaitForSingleObject(input->ready, 0) == (pending ? WAIT_OBJECT_0 : WAIT_TIMEOUT);
    ReleaseSRWLockShared(&input->lock);
    return match;
}
static compat_console_io_reply compat_vm_test_dispatch(compat_vm_io *io,
    const compat_console_io_request *q, void *data, DWORD expected)
{
    HANDLE cancel[4] = {0};
    compat_console_io_reply r = {.data = data};
    COMPAT_VM_TEST_CHECK(!compat_vm_io_dispatch(io, cancel, q, &r));
    COMPAT_VM_TEST_CHECK((r.result != 0) == (expected == ERROR_SUCCESS));
    COMPAT_VM_TEST_CHECK(r.error == expected);
    return r;
}

static void compat_vm_test_titles(compat_vm_io *a, compat_vm_io *b, char *title)
{
    char data[COMPAT_CONSOLE_IO_TILE_BYTES], full[300];
    compat_console_io_request visible = {.operation = COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A};
    compat_console_io_request logical = {.operation = COMPAT_CONSOLE_IO_GET_TITLE_A};
    compat_console_io_request set = {.operation = COMPAT_CONSOLE_IO_SET_TITLE_A};
    compat_console_io_request publish = {.operation = COMPAT_CONSOLE_IO_PUBLISH_TITLE_A,
        .data = (BYTE *)title, .bytes = sizeof("VM A")};
    compat_console_io_reply r;

    title[3] = 'Z';
    r = compat_vm_test_dispatch(a, &visible, data, 0);
    COMPAT_VM_TEST_CHECK(r.bytes == 5 && !strcmp(data, "VM A"));
    compat_vm_test_dispatch(a, &publish, data, 0);
    title[3] = 'Y';
    --publish.bytes; /* Missing terminator must not replace the copied title. */
    compat_vm_test_dispatch(a, &publish, data, ERROR_INVALID_PARAMETER);
    compat_vm_test_dispatch(a, &visible, data, 0);
    COMPAT_VM_TEST_CHECK(!strcmp(data, "VM Z"));
    compat_vm_test_dispatch(b, &visible, data, 0);
    COMPAT_VM_TEST_CHECK(!strcmp(data, "VM B"));

    memset(full, 'L', sizeof(full) - 1);
    full[sizeof(full) - 1] = 0;
    set.data = (BYTE *)full; set.bytes = sizeof(full);
    compat_vm_test_dispatch(a, &set, data, 0);
    publish.data = (BYTE *)"Caption"; publish.bytes = sizeof("Caption");
    compat_vm_test_dispatch(a, &publish, data, 0);
    logical.state.count = sizeof(data);
    r = compat_vm_test_dispatch(a, &logical, data, 0);
    COMPAT_VM_TEST_CHECK(r.state.count == 299 && r.bytes == 300 && !strcmp(data, full));
    compat_vm_test_dispatch(b, &logical, data, 0);
    COMPAT_VM_TEST_CHECK(!strcmp(data, "VM B"));
    logical.state.count = 4;
    r = compat_vm_test_dispatch(a, &logical, data, 0);
    COMPAT_VM_TEST_CHECK(!r.state.count && r.bytes == 1 && !data[0]);
    logical.state.count = 0;
    r = compat_vm_test_dispatch(a, &logical, data, 0);
    COMPAT_VM_TEST_CHECK(!r.bytes && !r.state.count);
    --set.bytes;
    compat_vm_test_dispatch(a, &set, data, ERROR_INVALID_PARAMETER);
    logical.state.count = sizeof(data);
    r = compat_vm_test_dispatch(a, &logical, data, 0);
    COMPAT_VM_TEST_CHECK(r.state.count == 299 && !strcmp(data, full));
    set.data = (BYTE *)""; set.bytes = 1;
    compat_vm_test_dispatch(a, &set, data, 0);
    memset(data, 0x7e, sizeof(data));
    r = compat_vm_test_dispatch(a, &logical, data, 0);
    COMPAT_VM_TEST_CHECK(!r.state.count && !r.bytes && data[0] == 0x7e);
    compat_vm_test_dispatch(a, &visible, data, 0);
    COMPAT_VM_TEST_CHECK(!strcmp(data, "Caption"));
}

static void compat_vm_test_read_events(compat_vm_io *io, compat_console_io_input *events,
    unsigned capacity, unsigned expected)
{
    compat_console_io_request q = {.operation = COMPAT_CONSOLE_IO_READ_INPUT};
    compat_console_io_reply r;
    q.state.count = capacity;
    r = compat_vm_test_dispatch(io, &q, events, 0);
    COMPAT_VM_TEST_CHECK(r.state.count == expected);
    COMPAT_VM_TEST_CHECK(r.bytes == expected * sizeof(*events));
}

static void compat_vm_test_prepend(compat_vm_io *io, compat_console_io_input *events,
    unsigned count, DWORD expected)
{
    compat_console_io_request q = {.operation = COMPAT_CONSOLE_IO_PREPEND_KEYS,
        .data = (BYTE *)events, .bytes = (DWORD)(sizeof(*events) * count)};
    q.state.count = count;
    compat_console_io_reply r = compat_vm_test_dispatch(io, &q, NULL, expected);
    if (!expected) COMPAT_VM_TEST_CHECK(r.state.count == count);
}

static void compat_vm_test_keyboard_queue(compat_vm_io *a, compat_vm_io *b, const KEY_EVENT_RECORD *key)
{
    compat_console_io_input records[COMPAT_CONSOLE_IO_INPUT_CAPACITY], returned[2] = {0};
    compat_console_io_request q = {.operation = COMPAT_CONSOLE_IO_READ_INPUT};
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_io_ready(a), 0) == WAIT_TIMEOUT);
    COMPAT_VM_TEST_CHECK(!compat_vm_input_keys(compat_vm_io_input(a), key, 1));
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_io_ready(a), 0) == WAIT_OBJECT_0);
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(b, FALSE));
    q.state.count = 1; q.state.mode = 1;
    compat_vm_test_dispatch(a, &q, records, ERROR_INVALID_PARAMETER);
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(a, TRUE));
    compat_vm_test_read_events(a, records, 1, 1);
    COMPAT_VM_TEST_CHECK(records[0].event.key.character == 'a');
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_io_ready(a), 0) == WAIT_TIMEOUT);
    for (unsigned i = 0; i < _countof(records); ++i)
        COMPAT_VM_TEST_CHECK(!compat_vm_input_keys(compat_vm_io_input(a), key, 1));
    COMPAT_VM_TEST_CHECK(compat_vm_input_keys(compat_vm_io_input(a), key, 1) == ERROR_NOT_ENOUGH_MEMORY);
    compat_vm_io_finish(a);
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(a, TRUE));
    compat_vm_test_read_events(a, records, _countof(records), _countof(records));
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(a, FALSE));

    returned[0].type = returned[1].type = KEY_EVENT;
    returned[0].event.key.repeat = returned[1].event.key.repeat = 1;
    returned[0].event.key.character = 'x'; returned[1].event.key.character = 'y';
    COMPAT_VM_TEST_CHECK(!compat_vm_input_keys(compat_vm_io_input(a), key, 1));
    returned[1].reserved = 1;
    compat_vm_test_prepend(a, returned, 2, ERROR_INVALID_DATA);
    returned[1].reserved = 0;
    compat_vm_test_prepend(a, returned, 2, 0);
    compat_vm_test_read_events(a, records, 3, 3);
    COMPAT_VM_TEST_CHECK(records[0].event.key.character == 'x' &&
        records[1].event.key.character == 'y' && records[2].event.key.character == 'a');
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_io_ready(a), 0) == WAIT_TIMEOUT);
}

static void compat_vm_test_mouse_queue(compat_vm_io *a, compat_vm_io *b)
{
    MOUSE_EVENT_RECORD mouse = {{4, 9}, FROM_LEFT_1ST_BUTTON_PRESSED, SHIFT_PRESSED, 0};
    compat_console_io_input received, returned;
    COMPAT_VM_TEST_CHECK(!compat_vm_input_mouse(compat_vm_io_input(a), &mouse));
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(b, FALSE));
    compat_vm_test_read_events(a, &received, 1, 1);
    COMPAT_VM_TEST_CHECK(received.type == MOUSE_EVENT && received.event.mouse.x == 4 &&
        received.event.mouse.y == 9 && received.event.mouse.buttons == FROM_LEFT_1ST_BUTTON_PRESSED &&
        received.event.mouse.control == SHIFT_PRESSED);
    returned = received;
    returned.event.mouse.x = -1;
    compat_vm_test_prepend(a, &returned, 1, ERROR_INVALID_DATA);
    returned.event.mouse.x = 4;
    compat_vm_test_prepend(a, &returned, 1, 0);
    compat_vm_test_read_events(a, &received, 1, 1);
    COMPAT_VM_TEST_CHECK(!memcmp(&received, &returned, sizeof(returned)));
    mouse.dwMousePosition.X = -1;
    COMPAT_VM_TEST_CHECK(compat_vm_input_mouse(compat_vm_io_input(a), &mouse) == ERROR_INVALID_PARAMETER);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_io_ready(a), 0) == WAIT_TIMEOUT);
}

static void compat_vm_test_modes(compat_vm_io *io)
{
    compat_console_io_request set = {.operation = COMPAT_CONSOLE_IO_SET_MODE};
    compat_console_io_request get = {.operation = COMPAT_CONSOLE_IO_GET_MODE};
    set.state.input = get.state.input = 1;
    set.state.mode = ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT;
    compat_vm_test_dispatch(io, &set, NULL, 0);
    COMPAT_VM_TEST_CHECK(compat_vm_test_dispatch(io, &get, NULL, 0).state.mode == set.state.mode);
    set.state.mode = ENABLE_LINE_INPUT;
    compat_vm_test_dispatch(io, &set, NULL, ERROR_NOT_SUPPORTED);
    set.state.input = get.state.input = 0;
    COMPAT_VM_TEST_CHECK(!compat_vm_test_dispatch(io, &get, NULL, 0).state.mode);
    set.state.mode = ENABLE_PROCESSED_OUTPUT;
    compat_vm_test_dispatch(io, &set, NULL, ERROR_NOT_SUPPORTED);
    set.state.mode = 0;
    compat_vm_test_dispatch(io, &set, NULL, 0);
}

static void compat_vm_test_provider_tests(compat_vm_continuation *continuation)
{
    struct { compat_vm_text_header h; BYTE cells[4]; } frame = {
        {2, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7, 'B', 7}};
    char title[] = "VM A";
    KEY_EVENT_RECORD key = {TRUE, 1, 'A', 0x1e, {.UnicodeChar = 'a'}, 0};
    compat_vm_text *text;
    compat_vm_io *a, *b;
    compat_console_io_input returned;
    compat_console_io_request q = {.operation = COMPAT_CONSOLE_IO_READ_INPUT};
    uint64_t generation = compat_vm_continuation_generation(continuation);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&frame, sizeof(frame), &text));
    COMPAT_VM_TEST_CHECK(!compat_vm_io_create(text, continuation, title, &a));
    COMPAT_VM_TEST_CHECK(!compat_vm_io_create(text, continuation, "VM B", &b));
    compat_vm_test_titles(a, b, title);
    compat_vm_test_keyboard_queue(a, b, &key);
    compat_vm_test_mouse_queue(a, b);
    compat_vm_test_modes(a);

    /* Reset failure keeps the FIFO intact for the retiring generation. */
    COMPAT_VM_TEST_CHECK(!compat_vm_input_keys(compat_vm_io_input(b), &key, 1));
    compat_vm_test_reset_failure = compat_vm_io_ready(b);
    q.state.count = 1;
    COMPAT_VM_TEST_CHECK(!compat_vm_test_dispatch(b, &q, &returned, ERROR_INVALID_HANDLE).bytes);
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(b, TRUE));
    compat_vm_test_reset_failure = NULL;
    COMPAT_VM_TEST_CHECK(compat_vm_input_return(compat_vm_io_input(b), 1, generation + 1) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(b, TRUE));
    COMPAT_VM_TEST_CHECK(!compat_vm_input_return(compat_vm_io_input(b), 1, generation));
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(b, FALSE));
    COMPAT_VM_TEST_CHECK(!compat_vm_input_return(compat_vm_io_input(b), 1, generation)); /* No duplicate. */
    compat_vm_io_destroy(b);
    compat_vm_test_lock();
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_read_input(1, generation, &returned, TRUE));
    COMPAT_VM_TEST_CHECK(returned.event.key.character == 'a' && returned.event.key.scan == 0x1e);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_read_input(1, generation, &returned, TRUE) == ERROR_NO_MORE_ITEMS);
    compat_vm_test_unlock();
    compat_vm_io_destroy(a);
    compat_vm_text_destroy(text);
}

static void compat_vm_test_application_tests(uint64_t token, compat_vm_continuation *request)
{
    unsigned i;
    HANDLE cancel = CreateEventW(NULL, TRUE, FALSE, NULL);
    COMPAT_VM_TEST_CHECK(cancel != NULL);
    compat_vm_test_application_published = CreateEventW(NULL, TRUE, FALSE, NULL);
    COMPAT_VM_TEST_CHECK(compat_vm_test_application_published != NULL);
    for (i = 0; i < 20; ++i) {
        BOOL simultaneous = i >= 18;
        unsigned outcome = simultaneous ? i - 14 : i % 6;
        compat_vm_test_application_context context = {0};
        uint64_t serial, ticket = 0;
        uint32_t size;
        compat_vm_wake_identity wake;
        HANDLE thread;
        struct { compat_vm_text_header header; BYTE cells[4]; } frame = {
            {2, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7, 'B', 7}};
        compat_console_io_request operation = {0};
        compat_console_io_reply reply = {0};
        struct { compat_console_text_style style; BYTE cells[4]; } video_frame = {0};
        compat_console_video_description description = {0};
        context.request = request;
        context.implicit = i >= 6;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&frame, sizeof(frame), &context.text));
        COMPAT_VM_TEST_CHECK(!compat_vm_io_create(context.text, request, "test", &context.io));
        if (i >= 12) {
            HANDLE waits[4] = {0};
            video_frame.style.font_height = 16; video_frame.style.cursor_column = 1;
            video_frame.cells[0] = 'C'; video_frame.cells[1] = 7;
            video_frame.cells[2] = 'D'; video_frame.cells[3] = 7;
            description.kind = COMPAT_CONSOLE_VIDEO_TEXT_FRAME;
            description.width = 2; description.height = 1; description.stride = 4;
            description.bytes = sizeof(video_frame);
            operation.operation = COMPAT_CONSOLE_IO_VIDEO_BEGIN; operation.state.mode = 1;
            operation.bytes = sizeof(description); operation.data = (BYTE *)&description;
            COMPAT_VM_TEST_CHECK(!compat_vm_application_dispatch(request, context.text, waits, &operation, &reply) && reply.result);
            operation.operation = COMPAT_CONSOLE_IO_VIDEO_DATA;
            operation.bytes = COMPAT_CONSOLE_IO_TILE_BYTES; operation.data = (BYTE *)&video_frame;
            COMPAT_VM_TEST_CHECK(!compat_vm_application_dispatch(request, context.text, waits, &operation, &reply) && reply.result);
            operation.operation = COMPAT_CONSOLE_IO_BARRIER; operation.bytes = 0; operation.data = NULL;
            COMPAT_VM_TEST_CHECK(!compat_vm_application_dispatch(request, context.text, waits, &operation, &reply));
            COMPAT_VM_TEST_CHECK(reply.error == ERROR_BUSY && compat_vm_text_pending(context.text) == 2);
            context.final_operation.operation = COMPAT_CONSOLE_IO_VIDEO_DATA;
            context.final_operation.state.mode = 1;
            context.final_operation.state.count = COMPAT_CONSOLE_IO_TILE_BYTES;
            context.final_operation.bytes = sizeof(video_frame) - COMPAT_CONSOLE_IO_TILE_BYTES;
            context.final_operation.data = (BYTE *)&video_frame + COMPAT_CONSOLE_IO_TILE_BYTES;
        }
        if (!context.implicit) {
            operation.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
            COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(context.text, &operation, &reply));
            operation.operation = COMPAT_CONSOLE_IO_CURSOR_POSITION;
            operation.state.x = 1;
            COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(context.text, &operation, &reply));
        }
        if (outcome < 4) context.cancellation[outcome] = cancel;
        if (outcome == 4 || simultaneous) context.cancellation[0] = context.cancellation[3] = cancel;
        compat_vm_test_lock();
        COMPAT_VM_TEST_CHECK(!compat_vm_notification_snapshot(&serial));
        compat_vm_test_unlock();
        COMPAT_VM_TEST_CHECK(!compat_vm_notification_acknowledge(serial));
        compat_vm_test_acknowledge(); /* emulate the CPU acknowledging the previous IRQ */
        COMPAT_VM_TEST_CHECK(ResetEvent(compat_vm_test_application_published) && ResetEvent(cancel));
        thread = CreateThread(NULL, 0, compat_vm_test_apply_from_channel, &context, 0, NULL);
        COMPAT_VM_TEST_CHECK(thread != NULL);
        COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_test_application_published, INFINITE) == WAIT_OBJECT_0);
        COMPAT_VM_TEST_CHECK(!compat_vm_wake_take(&wake));
        COMPAT_VM_TEST_CHECK(compat_vm_continuation_read_io(token, 1, &ticket, NULL, 0, &size) == ERROR_INSUFFICIENT_BUFFER);
        COMPAT_VM_TEST_CHECK(size == sizeof(frame) + (i >= 12 ? sizeof(compat_vm_video_application) + sizeof(video_frame) : 0) && ticket);
        if (outcome < 4) COMPAT_VM_TEST_CHECK(SetEvent(cancel));
        else {
            /* Cancellation wakes the host, but the guest has the ICA lock
             * and records its final verdict before the host can finish. */
            if (simultaneous) { compat_vm_test_lock(); COMPAT_VM_TEST_CHECK(SetEvent(cancel)); }
            COMPAT_VM_TEST_CHECK(!compat_vm_continuation_ack_io(token, 1, ticket,
                outcome == 4 ? ERROR_SUCCESS : ERROR_WRITE_FAULT));
            if (simultaneous) compat_vm_test_unlock();
        }
        COMPAT_VM_TEST_CHECK(WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
        COMPAT_VM_TEST_CHECK(context.error == (DWORD)(outcome < 4 ? ERROR_OPERATION_ABORTED :
            outcome == 4 ? ERROR_SUCCESS : ERROR_WRITE_FAULT));
        COMPAT_VM_TEST_CHECK(compat_vm_continuation_read_io(token, 1, &ticket, NULL, 0, &size) == ERROR_NOT_FOUND);
        operation.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(context.text, &operation, &reply));
        COMPAT_VM_TEST_CHECK(reply.state.x == (outcome == 4 ? 1 : 0));
        COMPAT_VM_TEST_CHECK(!compat_vm_text_pending(context.text));
        /* Every failed publication released its candidate for the next one. */
        operation.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(context.text, &operation, &reply));
        operation.operation = COMPAT_CONSOLE_IO_PUBLICATION_ABORT;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(context.text, &operation, &reply));
        compat_vm_io_finish(context.io);
        compat_vm_io_destroy(context.io);
        compat_vm_text_destroy(context.text);
        CloseHandle(thread);
    }
    {
        HANDLE stopped[4] = {cancel, NULL, NULL, NULL};
        uint64_t ticket = 0;
        uint32_t size;
        COMPAT_VM_TEST_CHECK(SetEvent(cancel));
        COMPAT_VM_TEST_CHECK(compat_vm_application_publish(request, &(compat_vm_text_publication){"frame", 6}, stopped) == ERROR_OPERATION_ABORTED);
        COMPAT_VM_TEST_CHECK(compat_vm_continuation_read_io(token, 1, &ticket, NULL, 0, &size) == ERROR_NOT_FOUND);
        stopped[0] = INVALID_HANDLE_VALUE;
        COMPAT_VM_TEST_CHECK(compat_vm_application_publish(request, &(compat_vm_text_publication){"frame", 6}, stopped) == ERROR_INVALID_HANDLE);
    }
    CloseHandle(compat_vm_test_application_published); compat_vm_test_application_published = NULL;
    CloseHandle(cancel);
}
static void compat_vm_test_io_tests(uint64_t token, compat_vm_continuation *request)
{
    unsigned char bytes[] = {1, 2, 3}, copy[3] = {0};
    compat_vm_text_publication view = {bytes, sizeof(bytes)};
    uint64_t ticket, query = 0, next;
    uint32_t size;
    HANDLE ready, unused, thread;
    compat_vm_wake_identity wake;
    const compat_vm_completion terminal = {0, 1, 0};
    compat_vm_test_io_wait_context context;
    compat_vm_bridge_result bridge;
    uint32_t descriptor[7] = {0};
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_post_io(request, &view, &ticket, &ready));
    bytes[0] = 9; /* producer storage is not the retained guest job */
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 1 && wake.generation == 11);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(ready, 0) == WAIT_TIMEOUT);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_complete(request, &terminal) == ERROR_BUSY);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_post_io(request, &view, &next, &unused) == ERROR_BUSY);
    COMPAT_VM_TEST_CHECK(!next && !unused);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_read_io(token, 2, &query, NULL, 0, &size) == ERROR_ACCESS_DENIED);
    COMPAT_VM_TEST_CHECK(!query && !size);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_read_io(token, 1, &query, NULL, 0, &size) == ERROR_INSUFFICIENT_BUFFER);
    COMPAT_VM_TEST_CHECK(query == ticket && size == sizeof(bytes));
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_read_io(token, 1, &query, copy, sizeof(copy), &size));
    COMPAT_VM_TEST_CHECK(copy[0] == 1 && copy[1] == 2 && copy[2] == 3);
    memcpy(descriptor, &token, sizeof(token));
    memcpy(compat_vm_test_guest_memory, descriptor, sizeof(descriptor));
    compat_vm_bridge_bop(14, 0, 0, 0, 0, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(14, 0, 0, 0, 1, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_INVALID_FUNCTION && !bridge.serial_low && !bridge.serial_high);
    compat_vm_bridge_bop(9, 0, sizeof(descriptor), 1, 0, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(9, 0, sizeof(descriptor), 2, 1, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(9, 0, sizeof(descriptor), 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_INSUFFICIENT_BUFFER);
    memcpy(descriptor, compat_vm_test_guest_memory, sizeof(descriptor));
    COMPAT_VM_TEST_CHECK(descriptor[2] == (uint32_t)ticket && descriptor[3] == (uint32_t)(ticket >> 32));
    COMPAT_VM_TEST_CHECK(descriptor[5] == sizeof(bytes));
    descriptor[4] = 255; /* Invalid destination must not acknowledge application. */
    memcpy(compat_vm_test_guest_memory, descriptor, sizeof(descriptor));
    compat_vm_bridge_bop(9, 0, sizeof(descriptor), 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_INVALID_ADDRESS);
    descriptor[4] = 128;
    memcpy(compat_vm_test_guest_memory, descriptor, sizeof(descriptor));
    compat_vm_bridge_bop(9, 0, sizeof(descriptor), 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(!bridge.status && compat_vm_test_guest_memory[128] == 1 && compat_vm_test_guest_memory[130] == 3);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(ready, 0) == WAIT_TIMEOUT); /* copying is not application */
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_finish_io(request, ticket, 0) == ERROR_IO_INCOMPLETE);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_ack_io(token, 2, ticket, 0) == ERROR_ACCESS_DENIED);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_ack_io(token, 1, ticket + 1, 0) == ERROR_NOT_FOUND);
    descriptor[6] = ERROR_WRITE_FAULT;
    memcpy(compat_vm_test_guest_memory, descriptor, sizeof(descriptor));
    compat_vm_bridge_bop(10, 0, sizeof(descriptor), 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(!bridge.status);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_ack_io(token, 1, ticket, 0) == ERROR_INVALID_STATE);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_finish_io(request, ticket, 0) == ERROR_WRITE_FAULT);
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_post_io(request, &view, &next, &ready));
    COMPAT_VM_TEST_CHECK(next > ticket);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_ack_io(token, 1, ticket, 0) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_take(&wake));
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_finish_io(request, next, ERROR_CANCELLED) == ERROR_CANCELLED);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_ack_io(token, 1, next, 0) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_post_io(request, &view, &ticket, &ready));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_take(&wake));
    context.ready = ready; context.request = request; context.ticket = ticket;
    context.error = ERROR_IO_INCOMPLETE;
    thread = CreateThread(NULL, 0, compat_vm_test_finish_guest_io, &context, 0, NULL);
    COMPAT_VM_TEST_CHECK(thread != NULL);
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_ack_io(token, 1, ticket, 0));
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
    COMPAT_VM_TEST_CHECK(context.error == ERROR_SUCCESS);
    CloseHandle(thread);
    compat_vm_test_provider_tests(request);
    compat_vm_test_application_tests(token, request);
}
static void compat_vm_test_mouse(compat_vm_rundown *queue, compat_vm_io *io, compat_vm_io *peer, uint64_t token)
{
    compat_console_io_input received[2];
    compat_vm_bridge_result bridge;
    uint32_t mouse[7] = {(uint32_t)token, (uint32_t)(token >> 32), 3, 1, 4, 9, 3};
    memcpy(compat_vm_test_guest_memory, mouse, sizeof(mouse));
    COMPAT_VM_TEST_CHECK(compat_vm_input_mouse_bop(queue, 2, 0, 28) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(compat_vm_input_mouse_bop(queue, 1, 0, 24) == ERROR_INVALID_PARAMETER);
    compat_vm_bridge_bop(13, 0, 28, 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(!bridge.status);
    memset(compat_vm_test_guest_memory, 0xff, sizeof(compat_vm_test_guest_memory));
    compat_vm_test_read_events(io, received, 2, 1);
    COMPAT_VM_TEST_CHECK(received[0].type == MOUSE_EVENT);
    COMPAT_VM_TEST_CHECK(received[0].event.mouse.x == 4 && received[0].event.mouse.y == 9 && received[0].event.mouse.buttons == 1 &&
        received[0].event.mouse.control == SHIFT_PRESSED && received[0].event.mouse.flags == 0);
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(peer, FALSE));
    mouse[6] = 0x7f; /* BIOS modifiers and all three lock toggles. */
    memcpy(compat_vm_test_guest_memory, mouse, sizeof(mouse));
    COMPAT_VM_TEST_CHECK(!compat_vm_input_mouse_bop(queue, 1, 0, 28));
    compat_vm_test_read_events(io, received, 2, 1);
    COMPAT_VM_TEST_CHECK(received[0].event.mouse.control ==
        (SHIFT_PRESSED | LEFT_CTRL_PRESSED | LEFT_ALT_PRESSED |
         CAPSLOCK_ON | NUMLOCK_ON | SCROLLLOCK_ON));
    mouse[6] = 0x0c007c; /* Right Ctrl/Alt, three locks, no left side. */
    memcpy(compat_vm_test_guest_memory, mouse, sizeof(mouse));
    COMPAT_VM_TEST_CHECK(!compat_vm_input_mouse_bop(queue, 1, 0, 28));
    compat_vm_test_read_events(io, received, 2, 1);
    COMPAT_VM_TEST_CHECK(received[0].event.mouse.control ==
        (RIGHT_CTRL_PRESSED | RIGHT_ALT_PRESSED | CAPSLOCK_ON | NUMLOCK_ON | SCROLLLOCK_ON));
    mouse[0] ^= 0x80000000;
    memcpy(compat_vm_test_guest_memory, mouse, sizeof(mouse));
    COMPAT_VM_TEST_CHECK(compat_vm_input_mouse_bop(queue, 1, 0, 28) == ERROR_NOT_FOUND);
}

static void compat_vm_test_bios_keys(compat_vm_rundown *queue, compat_vm_io *io, uint64_t token)
{
    compat_console_io_input received[4];
    compat_vm_bridge_result bridge;
    unsigned i;
    uint32_t bios[7] = {(uint32_t)token, (uint32_t)(token >> 32), 0x1e,
        1, 0x1e61, 0, 0};
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 27) == ERROR_INVALID_PARAMETER);
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 250, 28) == ERROR_INVALID_ADDRESS);
    compat_vm_bridge_bop(11, 0, 28, 1, 0, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 2, 0, 28) == ERROR_NOT_FOUND);
    for (i = 2; i < 7; ++i) {
        uint32_t saved = bios[i];
        bios[i] = UINT32_MAX; memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
        COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_INVALID_DATA);
        bios[i] = saved;
    }
    bios[4] = 0; memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_NO_UNICODE_TRANSLATION);
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(io, FALSE));
    bios[4] = 0x1e61; memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    compat_vm_bridge_bop(11, 0, 28, 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(!bridge.status);
    /* A release must use this accepted make, not a second translation.
     * Its current BIOS flags may differ from those of the original make. */
    bios[3] = 0; bios[4] = 0; bios[5] = 0x170; bios[6] = 8;
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 2, 0, 28) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(!compat_vm_input_bios_key_bop(queue, 1, 0, 28));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_NOT_FOUND);
    memset(compat_vm_test_guest_memory, 0xff, sizeof(compat_vm_test_guest_memory));
    compat_vm_test_read_events(io, received, 2, 2);
    COMPAT_VM_TEST_CHECK(received[0].event.key.key_down == 1 && received[0].event.key.repeat == 1);
    COMPAT_VM_TEST_CHECK(received[0].event.key.virtual_key == 'A' && received[0].event.key.scan == 0x1e);
    COMPAT_VM_TEST_CHECK(received[0].event.key.character == 'a' && !received[0].event.key.control);
    COMPAT_VM_TEST_CHECK(!received[1].event.key.key_down && received[1].event.key.repeat == 1 && !received[1].event.key.character);
    COMPAT_VM_TEST_CHECK(received[1].event.key.virtual_key == 'A' && received[1].event.key.scan == 0x1e);
    COMPAT_VM_TEST_CHECK(received[1].event.key.control == (LEFT_CTRL_PRESSED | RIGHT_ALT_PRESSED |
        CAPSLOCK_ON | NUMLOCK_ON | SCROLLLOCK_ON));
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(io, FALSE));
    /* The E0 prefix is part of physical identity, even when BIOS
     * translation produces the same native scan for both keys. */
    bios[3] = 1; bios[4] = 0x1e61; bios[5] = bios[6] = 0;
    bios[2] = 0x1e; memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(!compat_vm_input_bios_key_bop(queue, 1, 0, 28));
    bios[2] = 0x9e; memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(!compat_vm_input_bios_key_bop(queue, 1, 0, 28));
    bios[3] = 0; bios[4] = 0;
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(!compat_vm_input_bios_key_bop(queue, 1, 0, 28));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_NOT_FOUND);
    bios[2] = 0x1e; memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(!compat_vm_input_bios_key_bop(queue, 1, 0, 28));
    compat_vm_test_read_events(io, received, 4, 4);
    COMPAT_VM_TEST_CHECK(received[0].event.key.key_down && !received[0].event.key.control);
    COMPAT_VM_TEST_CHECK(received[1].event.key.key_down && received[1].event.key.control == ENHANCED_KEY);
    COMPAT_VM_TEST_CHECK(!received[2].event.key.key_down && received[2].event.key.control == ENHANCED_KEY);
    COMPAT_VM_TEST_CHECK(!received[3].event.key.key_down && !received[3].event.key.control);
    /* A BIOS-only character is not another make of the already released
     * Alt key. It reconstructs a complete native pair atomically. */
    bios[2] = 0; bios[3] = 2; bios[4] = 'a';
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(!compat_vm_input_bios_key_bop(queue, 1, 0, 28));
    compat_vm_test_read_events(io, received, 4, 2);
    COMPAT_VM_TEST_CHECK(received[0].event.key.key_down && !received[1].event.key.key_down);
    COMPAT_VM_TEST_CHECK(received[0].event.key.character == 'a' && received[1].event.key.character == 'a');
    bios[2] = 0x38;
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_INVALID_DATA);
    bios[3] = 0; bios[4] = 0;
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_NOT_FOUND);
}

static void compat_vm_test_modifiers(compat_vm_rundown *queue, compat_vm_io *io, uint64_t token)
{
    compat_console_io_input received[4];
    unsigned i;
    uint32_t bios[7] = {(uint32_t)token, (uint32_t)(token >> 32), 0x1e};
    static const uint32_t modifiers[][5] = {
        {0x2a, VK_SHIFT, 2, 0, SHIFT_PRESSED},
        {0x36, VK_SHIFT, 1, 0, SHIFT_PRESSED},
        {0x1d, VK_CONTROL, 0x104, 0, LEFT_CTRL_PRESSED},
        {0x9d, VK_CONTROL, 4, 4, RIGHT_CTRL_PRESSED | ENHANCED_KEY},
        {0x38, VK_MENU, 0x208, 0, LEFT_ALT_PRESSED},
        {0xb8, VK_MENU, 8, 8, RIGHT_ALT_PRESSED | ENHANCED_KEY}
    };
    for (i = 0; i < ARRAYSIZE(modifiers); ++i) {
        bios[2] = modifiers[i][0]; bios[3] = 1;
        bios[4] = bios[5] = bios[6] = 0;
        memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
        COMPAT_VM_TEST_CHECK(!compat_vm_input_bios_key_bop(queue, 1, 0, 28));
        bios[3] = 0; bios[5] = modifiers[i][2]; bios[6] = modifiers[i][3];
        memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
        COMPAT_VM_TEST_CHECK(!compat_vm_input_bios_key_bop(queue, 1, 0, 28));
        compat_vm_test_read_events(io, received, 4, 2);
        COMPAT_VM_TEST_CHECK(received[0].event.key.key_down && received[0].event.key.virtual_key == modifiers[i][1]);
        COMPAT_VM_TEST_CHECK(received[0].event.key.scan == (modifiers[i][0] & 127) && !received[0].event.key.character);
        COMPAT_VM_TEST_CHECK(received[0].event.key.control == modifiers[i][4]);
        COMPAT_VM_TEST_CHECK(!received[1].event.key.key_down && received[1].event.key.virtual_key == modifiers[i][1]);
        COMPAT_VM_TEST_CHECK(received[1].event.key.control == (modifiers[i][4] & ENHANCED_KEY));
    }
}

static void compat_vm_test_backpressure(compat_vm_rundown *queue, compat_vm_io *io, uint64_t token)
{
    compat_console_io_input received[1];
    unsigned i;
    uint32_t bios[7] = {(uint32_t)token, (uint32_t)(token >> 32), 0x1e};
    KEY_EVENT_RECORD filler = {TRUE, 1, 'B', 0x30, {'b'}, 0};
    /* A rejected make must not invent a later release. Conversely,
     * backpressure on release must retain the accepted make. */
    for (i = 0; i < COMPAT_CONSOLE_IO_INPUT_CAPACITY; ++i)
        COMPAT_VM_TEST_CHECK(!compat_vm_input_keys(compat_vm_io_input(io), &filler, 1));
    bios[3] = 1; bios[4] = 0x1e61;
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_NOT_ENOUGH_MEMORY);
    bios[3] = 0; bios[4] = 0;
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_NOT_FOUND);
    compat_vm_test_read_events(io, received, 1, 1);
    COMPAT_VM_TEST_CHECK(received[0].event.key.virtual_key == 'B');
    bios[2] = 0; bios[3] = 2; bios[4] = 'a';
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_NOT_ENOUGH_MEMORY);
    bios[2] = 0x1e;
    bios[3] = 1; bios[4] = 0x1e61;
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(!compat_vm_input_bios_key_bop(queue, 1, 0, 28));
    bios[3] = 0; bios[4] = 0;
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_NOT_ENOUGH_MEMORY);
    for (i = 0; i < COMPAT_CONSOLE_IO_INPUT_CAPACITY; ++i) {
        compat_vm_test_read_events(io, received, 1, 1);
        COMPAT_VM_TEST_CHECK(received[0].event.key.virtual_key == (uint32_t)(i + 1 == COMPAT_CONSOLE_IO_INPUT_CAPACITY ? 'A' : 'B'));
    }
    COMPAT_VM_TEST_CHECK(!compat_vm_input_bios_key_bop(queue, 1, 0, 28));
    COMPAT_VM_TEST_CHECK(compat_vm_input_bios_key_bop(queue, 1, 0, 28) == ERROR_NOT_FOUND);
    compat_vm_test_read_events(io, received, 1, 1);
    COMPAT_VM_TEST_CHECK(!received[0].event.key.key_down);
    COMPAT_VM_TEST_CHECK(received[0].event.key.virtual_key == 'A' && !received[0].event.key.character);
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(io, FALSE));
}

static void compat_vm_test_input_bop(compat_vm_rundown *queue, compat_vm_io *io, compat_vm_io *peer, uint64_t token)
{
    compat_vm_bridge_result bridge;
    compat_vm_bridge_bop(11, 0, 28, 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_NOT_READY);
    compat_worker_exit_rundown = queue;
    /* The retired translated-event selector must not consume guest input. */
    compat_vm_bridge_bop(16, 0, 32, 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_INVALID_FUNCTION);
    compat_vm_bridge_bop(16, 0, 32, 1, 0, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(io, FALSE));
    COMPAT_VM_TEST_CHECK(compat_vm_test_input_matches(peer, FALSE));
    compat_vm_test_mouse(queue, io, peer, token);
    compat_vm_test_bios_keys(queue, io, token);
    compat_vm_test_modifiers(queue, io, token);
    compat_vm_test_backpressure(queue, io, token);
    compat_worker_exit_rundown = NULL;
}

static DWORD compat_vm_test_modal(struct compat_console_endpoint *target, BOOL mode, DWORD count)
{
    COMPAT_VM_TEST_CHECK(target==(struct compat_console_endpoint *)&compat_vm_test_cpu);
    COMPAT_VM_TEST_CHECK(mode==TRUE && count==7);
    return ERROR_CANCELLED;
}

static void compat_vm_test_modal_route(compat_vm_io *io, compat_vm_io *peer)
{
    compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_WINDOW_MODAL};
    q.state.mode=TRUE;
    q.state.count=7;
    compat_vm_io_bind_modal(io,compat_vm_test_modal,(struct compat_console_endpoint *)&compat_vm_test_cpu);
    compat_vm_test_dispatch(io,&q,NULL,ERROR_CANCELLED);
    compat_vm_test_dispatch(peer,&q,NULL,ERROR_NOT_SUPPORTED);
    compat_vm_io_bind_modal(io,NULL,NULL);
    compat_vm_test_dispatch(io,&q,NULL,ERROR_NOT_SUPPORTED);
}

static void compat_vm_test_input_routes(compat_vm_continuation *a, compat_vm_continuation *b,
    uint64_t one, uint64_t two)
{
    compat_vm_rundown queue = {0};
    compat_vm_input_job jobs[2] = {0};
    compat_vm_io *io, *peer;
    struct { compat_vm_text_header h; BYTE cells[4]; } frame = {
        {2, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7, 'B', 7}};
    compat_vm_text *text;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&frame, sizeof(frame), &text));

    COMPAT_VM_TEST_CHECK(!compat_vm_io_create(text, a, "VM A", &io));
    COMPAT_VM_TEST_CHECK(!compat_vm_io_create(text, b, "VM B", &peer));
    COMPAT_VM_TEST_CHECK(compat_vm_io_ready(io) == compat_vm_io_input(io)->ready);
    COMPAT_VM_TEST_CHECK(compat_vm_io_ready(peer) == compat_vm_io_input(peer)->ready);
    compat_vm_test_modal_route(io,peer);
    InitializeSRWLock(&queue.lock);
    InitializeConditionVariable(&queue.changed);
    queue.jobs = jobs;
    jobs[0].vm = 1; jobs[0].token = one; jobs[0].input = compat_vm_io_input(io);
    jobs[1].vm = 2; jobs[1].token = two; jobs[1].input = compat_vm_io_input(peer);
    jobs[0].next = &jobs[1];
    compat_vm_test_input_bop(&queue, io, peer, one);
    compat_vm_io_destroy(peer);
    compat_vm_io_destroy(io);
    compat_vm_text_destroy(text);
}

static void compat_vm_test_continuation_tests(void)
{
    const compat_vm_completion terminal = {0, 19, 0}, reentry = {0, 0, 1};
    compat_vm_completion result;
    compat_vm_continuation *a, *b;
    compat_vm_bridge_result bridge;
    compat_vm_wake_identity wake;
    compat_vm_test_completion_context context = {0};
    compat_vm_test_io_wait_context io_context = {0};
    uint64_t one, two, after_reset;
    WORD irq;
    HANDLE thread;
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_invalidated(NULL));
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_begin(1, &one, &a) == ERROR_NOT_READY && !one && !a);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_ready());
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(1, 11));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(2, 22));
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_begin(99, &one, &a) == ERROR_NOT_FOUND && !one && !a);
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_begin(1, &one, &a));
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_begin(2, &two, &b) && two > one);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(a), 0) == WAIT_TIMEOUT);
    compat_vm_continuation_retire(1, 10); /* another generation cannot cancel */
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(a), 0) == WAIT_TIMEOUT);
    compat_vm_test_input_routes(a, b, one, two);
    compat_vm_test_io_tests(one, a);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_consume(one, 1, &result) == ERROR_IO_INCOMPLETE);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_consume(one, 2, &result) == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(8,
        (uint32_t)one, (uint32_t)(one >> 32), 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_IO_INCOMPLETE && !bridge.value && !bridge.serial_low);
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_complete(b, &reentry));
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_complete(a, &terminal));
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(a), 0) == WAIT_TIMEOUT);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_complete(a, &terminal) == ERROR_INVALID_STATE);
    compat_vm_continuation_release(b); /* executor can leave before consumption */
    compat_vm_bridge_bop(8,
        (uint32_t)two, (uint32_t)(two >> 32), 2, 1, &bridge);
    COMPAT_VM_TEST_CHECK(!bridge.status && bridge.serial_low == 1);
    /* B's queued wake outlives both references to its continuation. */
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 2 && wake.generation == 22);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 1 && wake.generation == 11);
    compat_vm_bridge_bop(8,
        (uint32_t)one, (uint32_t)(one >> 32), 2, 1, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(8,
        (uint32_t)one, (uint32_t)(one >> 32), 1, 0, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(8,
        (uint32_t)one, (uint32_t)(one >> 32), 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(!bridge.status && bridge.value == 19);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(a), 0) == WAIT_OBJECT_0);
    compat_vm_bridge_bop(8,
        (uint32_t)one, (uint32_t)(one >> 32), 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(bridge.status == ERROR_NOT_FOUND && !bridge.value && !bridge.serial_low);
    compat_vm_continuation_release(a); /* or after consumption */

    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_begin(1, &one, &context.request));
    COMPAT_VM_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),compat_vm_continuation_invalidated(context.request),
        GetCurrentProcess(),&context.resume,SYNCHRONIZE,FALSE,0));
    thread = CreateThread(NULL, 0, compat_vm_test_complete_after_retirement, &context, 0, NULL);
    COMPAT_VM_TEST_CHECK(thread != NULL);
    compat_vm_bridge_bop(5, 11, 0, 1, 1, &bridge);
    COMPAT_VM_TEST_CHECK(!bridge.status);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(1, 12));
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
    COMPAT_VM_TEST_CHECK(context.error == ERROR_OPERATION_ABORTED);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_consume(one, 1, &result) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    CloseHandle(thread);
    CloseHandle(context.resume);

    compat_vm_continuation *older;
    uint64_t old_id;
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_begin(2, &old_id, &older));
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_begin(1, &one, &a));
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_begin(2, &two, &b));
    /* Retire B with an unacknowledged frame while A remains runnable. */
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_post_io(b, &(compat_vm_text_publication){"frame", 6},
        &io_context.ticket, &io_context.ready));
    io_context.request = b;
    thread = CreateThread(NULL, 0, compat_vm_test_finish_guest_io, &io_context, 0, NULL);
    COMPAT_VM_TEST_CHECK(thread && WaitForSingleObject(thread, 0) == WAIT_TIMEOUT);
    /* B has a second task completing during retirement. A must remain independent. */
    uint64_t racing;
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_begin(2, &racing, &context.request));
    context.error = ERROR_SUCCESS;
    context.resume = CreateEventW(NULL, FALSE, FALSE, NULL);
    COMPAT_VM_TEST_CHECK(context.resume != NULL);
    compat_vm_test_completion_thread = CreateThread(NULL, 0, compat_vm_test_complete_after_retirement, &context, 0, NULL);
    COMPAT_VM_TEST_CHECK(compat_vm_test_completion_thread != NULL);
    compat_vm_test_completion_gate = context.resume;
    compat_vm_bridge_bop(5, 22, 0, 2, 1, &bridge);
    if (context.error != ERROR_OPERATION_ABORTED)
        fprintf(stderr, "retiring VM completion returned %lu\n", context.error);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_completion_gate && context.error == ERROR_OPERATION_ABORTED);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_consume(racing, 2, &result) == ERROR_NOT_FOUND);
    CloseHandle(compat_vm_test_completion_thread);
    CloseHandle(context.resume);
    COMPAT_VM_TEST_CHECK(!bridge.status && WaitForSingleObject(io_context.ready, 0) == WAIT_OBJECT_0);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_consume(old_id, 2, &result) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(older), 0) == WAIT_OBJECT_0);
    compat_vm_continuation_abandon(older);
    compat_vm_continuation_release(older);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(thread, 10000) == WAIT_OBJECT_0);
    COMPAT_VM_TEST_CHECK(io_context.error == ERROR_OPERATION_ABORTED);
    CloseHandle(thread);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_ack_io(two, 2, io_context.ticket, 0) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_consume(one, 1, &result) == ERROR_IO_INCOMPLETE);
    compat_vm_continuation_release(b);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(2, 23));
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_begin(2, &two, &b));
    /* Failed notification must not expose a completed result. */
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_close());
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_complete(b, &terminal) == ERROR_NOT_READY);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_consume(two, 2, &result) == ERROR_IO_INCOMPLETE);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_open(&irq));
    compat_vm_bridge_bop(3, 0, 0, 0, 1, &bridge);
    COMPAT_VM_TEST_CHECK(!bridge.status);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(a), 0) == WAIT_OBJECT_0);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(b), 0) == WAIT_OBJECT_0);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_complete(a, &terminal) == ERROR_OPERATION_ABORTED);
    compat_vm_continuation_release(a);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_complete(b, &terminal) == ERROR_OPERATION_ABORTED);
    compat_vm_continuation_release(b);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_consume(two, 2, &result) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(1, 13));
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_begin(1, &after_reset, &a) && after_reset > two);
    io_context.request = a;
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_post_io(a, &(compat_vm_text_publication){"retirement", 11},
        &io_context.ticket, &io_context.ready));
    thread = CreateThread(NULL, 0, compat_vm_test_finish_guest_io, &io_context, 0, NULL);
    COMPAT_VM_TEST_CHECK(thread != NULL);
    compat_vm_bridge_bop(3, 0, 0, 0, 1, &bridge);
    COMPAT_VM_TEST_CHECK(!bridge.status);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
    COMPAT_VM_TEST_CHECK(io_context.error == ERROR_OPERATION_ABORTED);
    COMPAT_VM_TEST_CHECK(compat_vm_continuation_ack_io(after_reset, 1, io_context.ticket, 0) == ERROR_NOT_FOUND);
    CloseHandle(thread);
    compat_vm_continuation_release(a);
}

static void compat_vm_test_returned_input_tests(void)
{
    compat_console_io_input keys[40] = {0}, output[40] = {0};
    uint32_t i;
    WORD irq;
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(1, 301));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(2, 302));
    compat_vm_rundown group={0};
    compat_vm_continuation *pending;
    uint64_t token;
    COMPAT_VM_TEST_CHECK(!compat_vm_continuation_begin(1,&token,&pending));
    COMPAT_VM_TEST_CHECK(!compat_vm_rundown_close(&group) && group.closing);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(pending),0)==WAIT_OBJECT_0);
    compat_vm_continuation_release(pending);

    for (i = 0; i < 40; ++i) {
        keys[i].type = KEY_EVENT; keys[i].event.key.key_down = !(i & 1);
        keys[i].event.key.repeat = (WORD)(i + 1); keys[i].event.key.character = (WORD)('a' + i);
    }
    COMPAT_VM_TEST_CHECK(compat_vm_wake_return_input(1, 300, keys, 40) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_return_input(1, 301, keys, 40));
    compat_vm_test_lock();
    COMPAT_VM_TEST_CHECK(compat_vm_wake_read_input(2, 302, output, TRUE) == ERROR_NO_MORE_ITEMS);
    for (i = 0; i < 15; ++i) {
        COMPAT_VM_TEST_CHECK(!compat_vm_wake_read_input(1, 301, &output[i], FALSE));
        COMPAT_VM_TEST_CHECK(!memcmp(&keys[i], &output[i], sizeof(*keys)));
        COMPAT_VM_TEST_CHECK(!compat_vm_wake_read_input(1, 301, &output[i], TRUE));
    }
    COMPAT_VM_TEST_CHECK(!memcmp(keys, output, 15 * sizeof(*keys)));
    compat_vm_test_unlock();
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_return_input(1, 301, keys, 2));
    compat_vm_test_lock();
    for (i = 0; i < 27; ++i)
        COMPAT_VM_TEST_CHECK(!compat_vm_wake_read_input(1, 301, &output[i], TRUE));
    COMPAT_VM_TEST_CHECK(!memcmp(keys + 15, output, 25 * sizeof(*keys)));
    COMPAT_VM_TEST_CHECK(!memcmp(keys, output + 25, 2 * sizeof(*keys)));
    COMPAT_VM_TEST_CHECK(compat_vm_wake_read_input(1, 301, output, TRUE) == ERROR_NO_MORE_ITEMS);
    compat_vm_test_unlock();
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_return_input(1, 301, keys, 40));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_retire(1, 301));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(1, 303));
    COMPAT_VM_TEST_CHECK(compat_vm_wake_return_input(1, 301, keys, 1) == ERROR_NOT_FOUND);
    compat_vm_test_lock();
    COMPAT_VM_TEST_CHECK(compat_vm_wake_read_input(1, 301, output, TRUE) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_read_input(1, 303, output, TRUE) == ERROR_NO_MORE_ITEMS);
    compat_vm_test_unlock();
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_return_input(1, 303, keys, 40));
    compat_vm_wake_reset();
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(1, 304));
    compat_vm_test_lock();
    COMPAT_VM_TEST_CHECK(compat_vm_wake_read_input(1, 304, output, TRUE) == ERROR_NO_MORE_ITEMS);
    compat_vm_test_unlock();
    {
        uint32_t descriptor[3] = {304, 0, 437};
        compat_vm_bridge_result result;
        ZeroMemory(keys, sizeof(keys));
        keys[0].type = keys[1].type = KEY_EVENT;
        keys[0].event.key.key_down = 1; keys[0].event.key.repeat = 20;
        keys[0].event.key.character = 'z'; keys[0].event.key.scan = 0x2c; keys[0].event.key.virtual_key = 'Z';
        keys[1].event.key.repeat = 1; keys[1].event.key.scan = 0x2c; keys[1].event.key.virtual_key = 'Z';
        COMPAT_VM_TEST_CHECK(!compat_vm_wake_return_input(1, 304, keys, 2));
        memcpy(compat_vm_test_guest_memory, descriptor, sizeof(descriptor));
        compat_vm_bridge_bop(12, 0, 12, 1, 0, &result);
        COMPAT_VM_TEST_CHECK(result.status == ERROR_ACCESS_DENIED);
        compat_vm_bridge_bop(12, 0, 11, 1, 1, &result);
        COMPAT_VM_TEST_CHECK(result.status == ERROR_INVALID_PARAMETER);
        compat_vm_bridge_bop(12, 0, 12, 2, 1, &result);
        COMPAT_VM_TEST_CHECK(result.status == ERROR_NOT_FOUND);
        compat_vm_bridge_bop(12, 0, 12, 1, 1, &result);
        COMPAT_VM_TEST_CHECK(!result.status && result.value == 0x2c7a && result.serial_low == 20);
        compat_vm_bridge_bop(12, 0, 12, 1, 1, &result);
        COMPAT_VM_TEST_CHECK(result.status == ERROR_NO_MORE_ITEMS); /* Release is not another char. */
        keys[0].event.key.character = 0; keys[0].event.key.scan = 0x3b; keys[0].event.key.virtual_key = VK_F1;
        COMPAT_VM_TEST_CHECK(!compat_vm_wake_return_input(1, 304, keys, 1));
        compat_vm_bridge_bop(12, 0, 12, 1, 1, &result);
        COMPAT_VM_TEST_CHECK(!result.status && result.value == 0x3b00 && result.serial_low == 20);
        {
            const DWORD modifiers[] = {0, SHIFT_PRESSED, RIGHT_CTRL_PRESSED,
                RIGHT_ALT_PRESSED, SHIFT_PRESSED | RIGHT_CTRL_PRESSED,
                SHIFT_PRESSED | RIGHT_CTRL_PRESSED | RIGHT_ALT_PRESSED};
            const WORD scans[] = {0x85, 0x87, 0x89, 0x8b, 0x89, 0x8b};
            unsigned key, mode;
            for (key = 0; key != 2; ++key) {
                keys[0].event.key.scan = (WORD)(0x57 + key); keys[0].event.key.virtual_key = (WORD)(VK_F11 + key);
                for (mode = 0; mode != sizeof(scans) / sizeof(scans[0]); ++mode) {
                    keys[0].event.key.control = modifiers[mode];
                    COMPAT_VM_TEST_CHECK(!compat_vm_wake_return_input(1, 304, keys, 1));
                    compat_vm_bridge_bop(12, 0, 12, 1, 1, &result);
                    COMPAT_VM_TEST_CHECK(!result.status && result.value == (DWORD)((scans[mode] + key) << 8)
                        && result.serial_low == 20);
                }
            }
            keys[0].event.key.control = 0;
        }
        keys[0].event.key.character = 0x4e00;
        COMPAT_VM_TEST_CHECK(!compat_vm_wake_return_input(1, 304, keys, 1));
        compat_vm_bridge_bop(12, 0, 12, 1, 1, &result);
        COMPAT_VM_TEST_CHECK(result.status == ERROR_NO_UNICODE_TRANSLATION);
        compat_vm_test_lock();
        COMPAT_VM_TEST_CHECK(!compat_vm_wake_read_input(1, 304, output, FALSE));
        compat_vm_test_unlock();
        COMPAT_VM_TEST_CHECK(output[0].event.key.character == 0x4e00 && output[0].event.key.repeat == 20);
    }
    compat_vm_wake_reset();
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_close());
}

int main(void)
{
    WORD irq;
    uint64_t first;
    compat_vm_bridge_result result = {123, 456, 789, 0};
    compat_vm_wake_identity wake;
    compat_vm_test_start();
    compat_vm_test_cpu.edx = compat_vm_test_get_edx;
    compat_vm_test_cpu.esi = compat_vm_test_get_esi;
    compat_vm_test_cpu.ebx = compat_vm_test_get_ebx;
    compat_vm_test_cpu.protected_mode = compat_vm_test_get_pe;
    compat_vm_test_cpu.set_eax = compat_vm_test_set_eax;
    compat_vm_test_cpu.set_ebx = compat_vm_test_set_ebx;
    compat_vm_test_cpu.set_edx = compat_vm_test_set_edx;
    compat_vm_test_cpu.set_esi = compat_vm_test_set_esi;
    compat_vm_test_cpu.set_carry = compat_vm_test_set_cf;
    compat_vm_test_cpu.illegal_bop = compat_vm_test_illegal_bop;
    compat_vm_test_cpu.bop_operation = compat_vm_test_operation;
    compat_vm_test_cpu.virtual_mode = compat_vm_test_get_vm;
    compat_vm_test_cpu.privilege = compat_vm_test_get_cpl;
    COMPAT_VM_TEST_CHECK(!compat_vm_services_initialize(&compat_vm_test_bios[COMPAT_VM_DEVICE_BOP]) && GetLastError() == ERROR_INVALID_STATE);
    COMPAT_VM_TEST_CHECK(!compat_vm_services_initialize(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    compat_vm_test_bios[0xb1] = compat_vm_test_virtual_device_trap;
    compat_vm_test_bios[0xb2] = compat_vm_test_illegal_bop;
    COMPAT_VM_TEST_CHECK(compat_vm_services_initialize(&compat_vm_test_bios[COMPAT_VM_DEVICE_BOP]));
    COMPAT_VM_TEST_CHECK(compat_vm_services_initialize(&compat_vm_test_bios[COMPAT_VM_DEVICE_BOP]));
    compat_vm_test_eax = 3;
    compat_vm_test_bios[0xb1]();
    COMPAT_VM_TEST_CHECK(compat_vm_test_original_bop_calls == 1 && compat_vm_test_eax == 3 && !compat_vm_test_cpu_carry);
    compat_vm_test_bios[0xb2]();
    COMPAT_VM_TEST_CHECK(compat_vm_test_eax == ERROR_ACCESS_DENIED && compat_vm_test_cpu_carry && compat_vm_test_original_bop_calls == 1);
    compat_vm_test_cpu_pe = 1;
    compat_vm_test_cpu_vm = 1;
    compat_vm_test_bios[0xb2]();
    COMPAT_VM_TEST_CHECK(compat_vm_test_eax == ERROR_ACCESS_DENIED && compat_vm_test_original_bop_calls == 1);
    compat_vm_test_cpu_vm = 0;
    compat_vm_test_cpu_cpl = 3;
    compat_vm_test_bios[0xb2]();
    COMPAT_VM_TEST_CHECK(compat_vm_test_eax == ERROR_ACCESS_DENIED && compat_vm_test_original_bop_calls == 1);
    compat_vm_test_cpu_cpl = 0;
    compat_vm_test_ecx = 0x11223344;
    compat_vm_test_bios[0xb2]();
    COMPAT_VM_TEST_CHECK(compat_vm_test_ecx == 0x11223344 && compat_vm_test_eax == ERROR_INVALID_FUNCTION && !compat_vm_test_edx && !compat_vm_test_esi && compat_vm_test_cpu_carry && compat_vm_test_original_bop_calls == 1);
    compat_vm_bridge_bop(0, 0, 0, 0, 0, &result);
    COMPAT_VM_TEST_CHECK(result.status == ERROR_ACCESS_DENIED && !compat_vm_test_owner);
    compat_vm_bridge_bop(99, 0, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(result.status == ERROR_INVALID_FUNCTION && !compat_vm_test_owner);
    compat_vm_bridge_bop(0, 0, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(!result.status && result.value == 15);
    compat_vm_bridge_bop(1, 0, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(result.status == ERROR_NOT_READY);
    compat_vm_bridge_bop(1, 1, 1, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(result.status == ERROR_INVALID_PARAMETER);
    compat_vm_bridge_bop(248, 0, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(result.status == ERROR_INVALID_FUNCTION && !result.serial_low);
    compat_vm_bridge_bop(249, 0, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(result.status == ERROR_INVALID_FUNCTION && !result.serial_low);
    compat_vm_bridge_bop(4, 11, 0, 1, 1, &result);
    compat_guest_memory_cpu_access_current()->ica_lock();
    COMPAT_VM_TEST_CHECK(!result.status && !compat_vm_wake_publish(1, 11));
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_snapshot(&first));
    compat_guest_memory_cpu_access_current()->ica_unlock();
    compat_vm_bridge_bop(2, 0, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(!result.status && result.serial_low == (uint32_t)first);
    compat_vm_bridge_bop(6, (uint32_t)first, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(!result.status && result.value == 1 && result.serial_low == 11);
    compat_vm_bridge_bop(6, (uint32_t)first + 1, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(result.status == ERROR_INVALID_DATA);
    compat_vm_bridge_bop(6, (uint32_t)first, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(result.status == ERROR_NO_MORE_ITEMS);
    compat_vm_bridge_bop(5, 11, 0, 1, 1, &result);
    COMPAT_VM_TEST_CHECK(!result.status);
    compat_vm_bridge_bop(3, 0, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(!result.status && !compat_vm_test_owner);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_ready());
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(1, 11));
    compat_guest_memory_cpu_access_current()->ica_lock();
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_publish(1, 11));
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_snapshot(&first));
    compat_guest_memory_cpu_access_current()->ica_unlock();
    compat_vm_bridge_bop(3, 0, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(!result.status && !compat_vm_test_owner);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_retire(1, 11) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_register(1, 23) == ERROR_NOT_READY);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_ready());
    compat_vm_bridge_bop(3, 0, 0, 0, 1, &result);
    COMPAT_VM_TEST_CHECK(!result.status && !compat_vm_test_owner);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_depth);
    compat_vm_test_continuation_tests();
    compat_vm_test_returned_input_tests();
    compat_vm_test_stop();
    printf("PASS %ld provider and BOP contract assertions\n", compat_vm_test_assertions);
    return 0;
}
