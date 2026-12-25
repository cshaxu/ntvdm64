#include "compat/vm/mvdm_vm_io_interface.h"
#include "compat/vm/mvdm_vm_continuation_store_interface.h"
#include "mvdm_vm_executor.h"
#include "compat/vm/mvdm_vm_text_interface.h"
#include "compat/vm/mvdm_vm_notification_interface.h"
#include "compat/vm/mvdm_vm_bridge_interface.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/console/console_endpoint_interface.h"
#include "compat/include/host_context.h"
#include "compat/vm/mvdm_vm_wake_interface.h"
#include "compat/vm/mvdm_vm_application_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compat/worker/termination.c"

static unsigned compat_worker_test_stop_calls;
static uint32_t compat_worker_test_stop_code;
void host_applClose(void)
{
    ++compat_worker_test_stop_calls;
}
int compat_worker_host_escape_terminate_current(uint32_t code)
{
    if (!compat_worker_test_stop_calls) abort(); /* Original close must precede escape, even unbound. */
    compat_worker_test_stop_code = code;
    return 0;
}

/* This executor fixture has no bound host console endpoint. */
int compat_host_context_active(const compat_host_context *host)
{
    if (host) abort();
    return 0;
}

compat_host_context *__cdecl compat_host_context_current(void)
{
    return NULL;
}

DWORD compat_console_window_modal(compat_console_endpoint *endpoint, BOOL acquire, DWORD count)
{
    (void)acquire;
    (void)count;
    if (endpoint) abort();
    return ERROR_SUCCESS;
}

static unsigned compat_worker_test_original_bop_calls;
static uint32_t compat_worker_test_eax, compat_worker_test_ecx, compat_worker_test_edx, compat_worker_test_esi, compat_worker_test_ebx, compat_worker_test_cpu_cpl;
static int32_t compat_worker_test_cpu_pe, compat_worker_test_cpu_vm, compat_worker_test_cpu_carry;
void virtual_device_trap(void) { ++compat_worker_test_original_bop_calls; }
static void compat_worker_test_illegal_bop(void) { abort(); }
static unsigned compat_worker_test_test_operation(void) { return 14; }
void (*BIOS[256])(void);
ULONG c_getEDX(void) { return compat_worker_test_edx; }
ULONG c_getESI(void) { return compat_worker_test_esi; }
ULONG c_getEBX(void) { return compat_worker_test_ebx; }
uint32_t c_getCPL(void) { return compat_worker_test_cpu_cpl; }
int32_t c_getPE(void) { return compat_worker_test_cpu_pe; }
int32_t c_getVM(void) { return compat_worker_test_cpu_vm; }
void c_setEAX(ULONG value) { compat_worker_test_eax = value; }
void c_setEBX(ULONG value) { compat_worker_test_ebx = value; }
void c_setEDX(ULONG value) { compat_worker_test_edx = value; }
void c_setESI(ULONG value) { compat_worker_test_esi = value; }
void c_setCF(int32_t value) { compat_worker_test_cpu_carry = value; }

extern void host_ica_lock(void);
extern void host_ica_unlock(void);
extern WORD VDDReserveIrqLine(HANDLE, WORD);
extern BOOL VDDReleaseIrqLine(HANDLE, WORD);
extern BOOL RegisterEOIHook(int, void (*)(int, int));
extern BOOL RemoveEOIHook(int, void (*)(int, int));
extern void ica_hw_interrupt(ULONG, ULONG, LONG);
extern BOOL BiosKeyToInputRecord(PKEY_EVENT_RECORD);
extern int mvdm_softpc_guest_memory_copy_from(uint32_t, uint8_t *, uint32_t);
extern int mvdm_softpc_guest_memory_copy_to(uint32_t, const uint8_t *, uint32_t);

extern void ica_hw_interrupt_cancel(ULONG, ULONG);

/* This fixture exercises the actual BOP adapter with controlled CPU endpoints. */
const compat_guest_memory_cpu_access *compat_guest_memory_cpu_access_current(void)
{
    static compat_guest_memory_cpu_access provider;
    provider.edx = c_getEDX;
    provider.esi = c_getESI;
    provider.ebx = c_getEBX;
    provider.protected_mode = c_getPE;
    provider.set_eax = c_setEAX;
    provider.set_ebx = c_setEBX;
    provider.set_edx = c_setEDX;
    provider.set_esi = c_setESI;
    provider.set_carry = c_setCF;
    provider.illegal_bop = compat_worker_test_illegal_bop;
    provider.bop_operation = compat_worker_test_test_operation;
    provider.virtual_mode = c_getVM;
    provider.privilege = c_getCPL;
    provider.ica_lock = host_ica_lock;
    provider.ica_unlock = host_ica_unlock;
    provider.reserve_irq = VDDReserveIrqLine;
    provider.release_irq = VDDReleaseIrqLine;
    provider.register_eoi = RegisterEOIHook;
    provider.remove_eoi = RemoveEOIHook;
    provider.raise_interrupt = ica_hw_interrupt;
    provider.cancel_interrupt = ica_hw_interrupt_cancel;
    provider.bios_key = BiosKeyToInputRecord;
    provider.copy_memory_from = mvdm_softpc_guest_memory_copy_from;
    provider.copy_memory_to = mvdm_softpc_guest_memory_copy_to;
    return &provider;
}

static unsigned char compat_worker_test_guest_memory[256];
compat_vm_rundown *compat_worker_exit_rundown;
/* Conversion itself is exercised by keycode_object_contract_fixture using
 * the actual original object. This substitute checks the ingress boundary. */
BOOL BiosKeyToInputRecord(PKEY_EVENT_RECORD key)
{
    if (key->wVirtualScanCode == 0x3b && !key->uChar.AsciiChar) {
        key->wVirtualKeyCode = VK_F1; key->wRepeatCount = 1;
        key->dwControlKeyState = 0; return TRUE;
    }
    if ((key->wVirtualScanCode != 0x1e && key->wVirtualScanCode != 0) || key->uChar.AsciiChar != 'a') return FALSE;
    key->wVirtualScanCode = 0x1e;
    key->wRepeatCount = 1; key->wVirtualKeyCode = 'A';
    key->uChar.UnicodeChar = L'a'; key->dwControlKeyState = 0;
    return TRUE;
}
HANDLE vm_io_reset_failure;
/* Ingress selection/capture has its own tests; these isolate notification. */
DWORD compat_vm_ingress_register(uint32_t callback)
{ return callback ? ERROR_SUCCESS : ERROR_NOT_READY; }
void compat_vm_ingress_reset(void) {}
DWORD compat_vm_command_admit(uint32_t vm, uint32_t address, uint32_t bytes, uint64_t *token)
{ (void)vm; (void)address; (void)bytes; *token = 0; return ERROR_INVALID_DATA; }
int mvdm_softpc_guest_memory_copy_from(uint32_t address, uint8_t *bytes, uint32_t count)
{
    if (address > sizeof(compat_worker_test_guest_memory) || count > sizeof(compat_worker_test_guest_memory) - address) return 0;
    memcpy(bytes, compat_worker_test_guest_memory + address, count); return 1;
}
int mvdm_softpc_guest_memory_copy_to(uint32_t address, const uint8_t *bytes, uint32_t count)
{
    if (address > sizeof(compat_worker_test_guest_memory) || count > sizeof(compat_worker_test_guest_memory) - address) return 0;
    memcpy(compat_worker_test_guest_memory + address, bytes, count); return 1;
}

/* Unit boundary substitutes only: these do not prove real PIC/guest delivery. */
static void (*compat_worker_test_eoi)(int, int);
static HANDLE compat_worker_test_owner;
static HANDLE compat_worker_test_application_published;
static CRITICAL_SECTION compat_worker_test_ica;
static int compat_worker_test_depth;
static LONG compat_worker_test_assertions;
#define COMPAT_WORKER_TEST_CHECK(x) do { InterlockedIncrement(&compat_worker_test_assertions); if (!(x)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
void host_ica_lock(void) { EnterCriticalSection(&compat_worker_test_ica); ++compat_worker_test_depth; }
static HANDLE compat_worker_test_completion_gate, compat_worker_test_completion_thread;
void host_ica_unlock(void)
{
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_depth > 0);
    HANDLE gate = --compat_worker_test_depth == 0 ? compat_worker_test_completion_gate : NULL;
    if (gate) compat_worker_test_completion_gate = NULL;
    LeaveCriticalSection(&compat_worker_test_ica);
    /* Run a pending completion at the first point a competing thread can enter. */
    if (gate) {
        COMPAT_WORKER_TEST_CHECK(SetEvent(gate));
        COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_completion_thread, INFINITE) == WAIT_OBJECT_0);
    }
}
WORD VDDReserveIrqLine(HANDLE h, WORD irq)
{
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_depth && irq == 0xffff && h);
    if (compat_worker_test_owner) return 0xffff;
    compat_worker_test_owner = h;
    return 15;
}
BOOL VDDReleaseIrqLine(HANDLE h, WORD irq)
{
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_depth && compat_worker_test_owner == h && irq == 15);
    compat_worker_test_owner = NULL;
    return TRUE;
}
BOOL RegisterEOIHook(int irq, void (*proc)(int, int))
{
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_depth && irq == 15);
    if (compat_worker_test_eoi) return FALSE;
    compat_worker_test_eoi = proc;
    return TRUE;
}
BOOL RemoveEOIHook(int irq, void (*proc)(int, int))
{
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_depth && irq == 15 && compat_worker_test_eoi == proc);
    compat_worker_test_eoi = NULL;
    return TRUE;
}
void ica_hw_interrupt(ULONG adapter, ULONG line, LONG count)
{
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_depth && compat_worker_test_owner && adapter == 1 && line == 7 && count == 1);
    if (compat_worker_test_application_published) SetEvent(compat_worker_test_application_published);
}
void ica_hw_interrupt_cancel(ULONG adapter, ULONG line)
{
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_depth && adapter == 1 && line == 7);
    compat_worker_test_eoi(15, -1);
}
typedef struct {
    HANDLE resume;
    compat_vm_continuation *request;
    DWORD error;
} compat_worker_test_completion_context;
static DWORD WINAPI compat_worker_test_complete_after_retirement(void *argument)
{
    compat_worker_test_completion_context *context = argument;
    const compat_vm_completion result = {0, 37, 0};
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(context->resume, INFINITE) == WAIT_OBJECT_0);
    context->error = compat_vm_continuation_complete(context->request, &result);
    compat_vm_continuation_release(context->request);
    return 0;
}
typedef struct compat_worker_test_io_wait_context {
    HANDLE ready;
    compat_vm_continuation *request;
    uint64_t ticket;
    DWORD error;
} compat_worker_test_io_wait_context;
static DWORD WINAPI compat_worker_test_finish_guest_io(void *argument)
{
    compat_worker_test_io_wait_context *context = argument;
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(context->ready, INFINITE) == WAIT_OBJECT_0);
    context->error = compat_vm_continuation_finish_io(context->request,
        context->ticket, 0);
    return 0;
}
typedef struct compat_worker_test_application_context {
    compat_vm_continuation *request;
    HANDLE cancellation[4];
    compat_vm_text *text;
    compat_vm_io *io;
    DWORD error;
    BOOL implicit;
    compat_console_io_request final_operation;
} compat_worker_test_application_context;
static DWORD WINAPI compat_worker_test_apply_from_channel(void *argument)
{
    compat_worker_test_application_context *context = argument;
    compat_console_io_request request = {0};
    compat_console_io_reply reply = {0};
    request.operation = context->implicit ? COMPAT_CONSOLE_IO_CURSOR_POSITION : COMPAT_CONSOLE_IO_PUBLICATION_END;
    if (context->implicit) request.state.x = 1;
    if (context->final_operation.operation) request = context->final_operation;
    /* The registry fixture verifies the channel reply and non-terminal status. */
    context->error = compat_vm_io_dispatch(context->io, context->cancellation, &request, &reply);
    if (!context->error) context->error = reply.error;
    COMPAT_WORKER_TEST_CHECK((reply.result != 0) == !context->error && !reply.bytes);
    return 0;
}
static BOOL compat_worker_test_input_matches(compat_vm_io *io, BOOL pending)
{
    compat_vm_input *input = compat_vm_io_input(io);
    AcquireSRWLockShared(&input->lock);
    BOOL match = (input->count != 0) == pending &&
        WaitForSingleObject(input->ready, 0) == (pending ? WAIT_OBJECT_0 : WAIT_TIMEOUT);
    ReleaseSRWLockShared(&input->lock);
    return match;
}
static void compat_worker_test_provider_tests(compat_vm_continuation *continuation)
{
    struct { compat_vm_text_header h; BYTE cells[4]; } frame = {
        {2, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7, 'B', 7}};
    compat_vm_text *text;
    compat_vm_io *a, *b;
    KEY_EVENT_RECORD key = {0};
    compat_console_io_request q = {0}; compat_console_io_reply r = {0};
    HANDLE cancel[4] = {0};
    BYTE data[COMPAT_CONSOLE_IO_TILE_BYTES];
    unsigned i; char title[] = "VM A";
    COMPAT_WORKER_TEST_CHECK(!compat_vm_text_create(&frame, sizeof(frame), &text));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_create(text, continuation, title, &a));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_create(text, continuation, "VM B", &b));
    title[3] = 'Z'; r.data = data;
    q.operation = COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
    COMPAT_WORKER_TEST_CHECK(r.result && r.bytes == 5 && !strcmp((char *)data, "VM A"));
    q.operation = COMPAT_CONSOLE_IO_PUBLISH_TITLE_A; q.data = (BYTE *)title; q.bytes = sizeof(title);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r) && r.result);
    title[3] = 'Y';
    --q.bytes; /* Missing terminator must not replace the copied title. */
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
    COMPAT_WORKER_TEST_CHECK(!r.result && r.error == ERROR_INVALID_PARAMETER);
    q.operation = COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A; q.data = NULL; q.bytes = 0;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
    COMPAT_WORKER_TEST_CHECK(r.result && !strcmp((char *)data, "VM Z"));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(b, cancel, &q, &r));
    COMPAT_WORKER_TEST_CHECK(r.result && !strcmp((char *)data, "VM B"));
    {
        char full_title[300];
        memset(full_title, 'L', sizeof(full_title) - 1); full_title[299] = 0;
        q.operation = COMPAT_CONSOLE_IO_SET_TITLE_A; q.data = (BYTE *)full_title; q.bytes = sizeof(full_title);
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r) && r.result);
        q.operation = COMPAT_CONSOLE_IO_PUBLISH_TITLE_A; q.data = (BYTE *)"Caption"; q.bytes = 8;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r) && r.result);
        q.operation = COMPAT_CONSOLE_IO_GET_TITLE_A; q.data = NULL; q.bytes = 0; q.state.count = sizeof(data);
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 299 && r.bytes == 300 && !strcmp((char *)data, full_title));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(b, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && !strcmp((char *)data, "VM B"));
        q.state.count = 4;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && !r.state.count && r.bytes == 1 && !data[0]);
        q.state.count = 0;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && !r.bytes && !r.state.count);
        q.operation = COMPAT_CONSOLE_IO_SET_TITLE_A; q.data = (BYTE *)full_title; q.bytes = 299;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(!r.result && r.error == ERROR_INVALID_PARAMETER);
        q.operation = COMPAT_CONSOLE_IO_GET_TITLE_A; q.data = NULL; q.bytes = 0; q.state.count = sizeof(data);
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 299 && !strcmp((char *)data, full_title));
        q.operation = COMPAT_CONSOLE_IO_SET_TITLE_A; q.data = (BYTE *)""; q.bytes = 1;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r) && r.result);
        q.operation = COMPAT_CONSOLE_IO_GET_TITLE_A; q.data = NULL; q.bytes = 0;
        memset(data, 0x7e, sizeof(data));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && !r.state.count && !r.bytes && data[0] == 0x7e);
        q.operation = COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A; q.state.count = 0;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && !strcmp((char *)data, "Caption"));
    }
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_io_ready(a), 0) == WAIT_TIMEOUT);
    key.bKeyDown = TRUE; key.wRepeatCount = 1; key.wVirtualKeyCode = 'A';
    key.wVirtualScanCode = 0x1e; key.uChar.UnicodeChar = 'a';
    COMPAT_WORKER_TEST_CHECK(!compat_vm_input_keys(compat_vm_io_input(a), &key, 1));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_io_ready(a), 0) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(b, FALSE));
    q.operation = COMPAT_CONSOLE_IO_READ_INPUT; q.state.count = 1; q.state.mode = 1;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
    COMPAT_WORKER_TEST_CHECK(!r.result && r.error == ERROR_INVALID_PARAMETER);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(a, TRUE));
    q.state.mode = 0;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
    COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 1 && !r.error);
    COMPAT_WORKER_TEST_CHECK(r.bytes == sizeof(compat_console_io_input));
    COMPAT_WORKER_TEST_CHECK(((compat_console_io_input *)data)->event.key.character == 'a');
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_io_ready(a), 0) == WAIT_TIMEOUT);
    for (i = 0; i < COMPAT_CONSOLE_IO_INPUT_CAPACITY; ++i) COMPAT_WORKER_TEST_CHECK(!compat_vm_input_keys(compat_vm_io_input(a), &key, 1));
    COMPAT_WORKER_TEST_CHECK(compat_vm_input_keys(compat_vm_io_input(a), &key, 1) == ERROR_NOT_ENOUGH_MEMORY);
    compat_vm_io_finish(a);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(a, TRUE));
    q.state.count = COMPAT_CONSOLE_IO_INPUT_CAPACITY;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
    COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == COMPAT_CONSOLE_IO_INPUT_CAPACITY);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(a, FALSE));
    {
        compat_console_io_input returned[2] = {0};
        returned[0].type = returned[1].type = KEY_EVENT;
        returned[0].event.key.repeat = returned[1].event.key.repeat = 1;
        returned[0].event.key.character = 'x'; returned[1].event.key.character = 'y';
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_keys(compat_vm_io_input(a), &key, 1));
        q.operation = COMPAT_CONSOLE_IO_PREPEND_KEYS; q.state.count = 2;
        q.data = (BYTE *)returned; q.bytes = sizeof(returned);
        returned[1].reserved = 1;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(!r.result && r.error == ERROR_INVALID_DATA);
        returned[1].reserved = 0;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 2);
        q.operation = COMPAT_CONSOLE_IO_READ_INPUT; q.state.count = 3; q.data = NULL; q.bytes = 0;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 3);
        COMPAT_WORKER_TEST_CHECK(((compat_console_io_input *)data)[0].event.key.character == 'x' &&
            ((compat_console_io_input *)data)[1].event.key.character == 'y' &&
            ((compat_console_io_input *)data)[2].event.key.character == 'a');
        COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_io_ready(a), 0) == WAIT_TIMEOUT);
    }
    {
        MOUSE_EVENT_RECORD mouse = {{4, 9}, FROM_LEFT_1ST_BUTTON_PRESSED, SHIFT_PRESSED, 0};
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_mouse(compat_vm_io_input(a), &mouse));
        COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(b, FALSE));
        q.operation = COMPAT_CONSOLE_IO_READ_INPUT; q.state.count = 1; q.state.mode = 0;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 1);
        COMPAT_WORKER_TEST_CHECK(((compat_console_io_input *)data)->type == MOUSE_EVENT &&
            ((compat_console_io_input *)data)->event.mouse.x == 4 && ((compat_console_io_input *)data)->event.mouse.y == 9 &&
            ((compat_console_io_input *)data)->event.mouse.buttons == FROM_LEFT_1ST_BUTTON_PRESSED &&
            ((compat_console_io_input *)data)->event.mouse.control == SHIFT_PRESSED);
        {
            compat_console_io_input returned = *(compat_console_io_input *)data;
            q.operation = COMPAT_CONSOLE_IO_PREPEND_KEYS; q.state.count = 1;
            q.data = (BYTE *)&returned; q.bytes = sizeof(returned);
            returned.event.mouse.x = -1;
            COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
            COMPAT_WORKER_TEST_CHECK(!r.result && r.error == ERROR_INVALID_DATA);
            returned.event.mouse.x = 4;
            COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
            COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 1);
            q.operation = COMPAT_CONSOLE_IO_READ_INPUT; q.data = NULL; q.bytes = 0;
            COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
            COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 1 && !memcmp(data, &returned, sizeof(returned)));
        }
        mouse.dwMousePosition.X = -1;
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_mouse(compat_vm_io_input(a), &mouse) == ERROR_INVALID_PARAMETER);
        COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_io_ready(a), 0) == WAIT_TIMEOUT);
    }
    q.operation = COMPAT_CONSOLE_IO_SET_MODE; q.state.input = 1;
    q.state.mode = ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r) && r.result);
    q.operation = COMPAT_CONSOLE_IO_GET_MODE;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r) && r.result);
    COMPAT_WORKER_TEST_CHECK(r.state.mode == q.state.mode);
    q.operation = COMPAT_CONSOLE_IO_SET_MODE; q.state.mode = ENABLE_LINE_INPUT;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
    COMPAT_WORKER_TEST_CHECK(!r.result && r.error == ERROR_NOT_SUPPORTED);
    q.operation = COMPAT_CONSOLE_IO_GET_MODE; q.state.input = 0;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r) && r.result && !r.state.mode);
    q.operation = COMPAT_CONSOLE_IO_SET_MODE; q.state.mode = ENABLE_PROCESSED_OUTPUT;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r));
    COMPAT_WORKER_TEST_CHECK(!r.result && r.error == ERROR_NOT_SUPPORTED);
    q.state.mode = 0;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(a, cancel, &q, &r) && r.result);
    /* A failed readiness reset is not a successful input transfer. Keep the
     * original FIFO intact so retirement cannot silently lose these keys.
     * Inject only this provider's reset failure; all handles remain valid. */
    COMPAT_WORKER_TEST_CHECK(!compat_vm_input_keys(compat_vm_io_input(b), &key, 1));
    vm_io_reset_failure = compat_vm_io_ready(b);
    ZeroMemory(&q, sizeof(q));
    q.operation = COMPAT_CONSOLE_IO_READ_INPUT; q.state.count = 1;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(b, cancel, &q, &r));
    COMPAT_WORKER_TEST_CHECK(!r.result && r.error == ERROR_INVALID_HANDLE && !r.bytes);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(b, TRUE));
    vm_io_reset_failure = NULL;
    {
        compat_console_io_input returned;
        uint64_t generation = compat_vm_continuation_generation(continuation);
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_return(compat_vm_io_input(b), 1, generation + 1) == ERROR_NOT_FOUND);
        COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(b, TRUE));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_return(compat_vm_io_input(b), 1, generation));
        COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(b, FALSE));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_return(compat_vm_io_input(b), 1, generation)); /* No duplicate. */
        compat_vm_io_destroy(b);
        host_ica_lock();
        COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_read_input(1, generation, &returned, TRUE));
        COMPAT_WORKER_TEST_CHECK(returned.event.key.character == 'a' && returned.event.key.scan == 0x1e);
        COMPAT_WORKER_TEST_CHECK(compat_vm_wake_read_input(1, generation, &returned, TRUE) == ERROR_NO_MORE_ITEMS);
        host_ica_unlock();
    }
    compat_vm_io_destroy(a); compat_vm_text_destroy(text);
}

static void compat_worker_test_application_tests(uint64_t token, compat_vm_continuation *request)
{
    unsigned i;
    HANDLE cancel = CreateEventW(NULL, TRUE, FALSE, NULL);
    COMPAT_WORKER_TEST_CHECK(cancel != NULL);
    compat_worker_test_application_published = CreateEventW(NULL, TRUE, FALSE, NULL);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_application_published != NULL);
    for (i = 0; i < 20; ++i) {
        BOOL simultaneous = i >= 18;
        unsigned outcome = simultaneous ? i - 14 : i % 6;
        compat_worker_test_application_context context = {0};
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
        COMPAT_WORKER_TEST_CHECK(!compat_vm_text_create(&frame, sizeof(frame), &context.text));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_create(context.text, request, "test", &context.io));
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
            COMPAT_WORKER_TEST_CHECK(!compat_vm_application_dispatch(request, context.text, waits, &operation, &reply) && reply.result);
            operation.operation = COMPAT_CONSOLE_IO_VIDEO_DATA;
            operation.bytes = COMPAT_CONSOLE_IO_TILE_BYTES; operation.data = (BYTE *)&video_frame;
            COMPAT_WORKER_TEST_CHECK(!compat_vm_application_dispatch(request, context.text, waits, &operation, &reply) && reply.result);
            operation.operation = COMPAT_CONSOLE_IO_BARRIER; operation.bytes = 0; operation.data = NULL;
            COMPAT_WORKER_TEST_CHECK(!compat_vm_application_dispatch(request, context.text, waits, &operation, &reply));
            COMPAT_WORKER_TEST_CHECK(reply.error == ERROR_BUSY && compat_vm_text_pending(context.text) == 2);
            context.final_operation.operation = COMPAT_CONSOLE_IO_VIDEO_DATA;
            context.final_operation.state.mode = 1;
            context.final_operation.state.count = COMPAT_CONSOLE_IO_TILE_BYTES;
            context.final_operation.bytes = sizeof(video_frame) - COMPAT_CONSOLE_IO_TILE_BYTES;
            context.final_operation.data = (BYTE *)&video_frame + COMPAT_CONSOLE_IO_TILE_BYTES;
        }
        if (!context.implicit) {
            operation.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
            COMPAT_WORKER_TEST_CHECK(!compat_vm_text_dispatch(context.text, &operation, &reply));
            operation.operation = COMPAT_CONSOLE_IO_CURSOR_POSITION;
            operation.state.x = 1;
            COMPAT_WORKER_TEST_CHECK(!compat_vm_text_dispatch(context.text, &operation, &reply));
        }
        if (outcome < 4) context.cancellation[outcome] = cancel;
        if (outcome == 4 || simultaneous) context.cancellation[0] = context.cancellation[3] = cancel;
        host_ica_lock();
        COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_snapshot(&serial));
        host_ica_unlock();
        COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_acknowledge(serial));
        compat_worker_test_eoi(15, 0); /* emulate the CPU acknowledging the previous IRQ */
        COMPAT_WORKER_TEST_CHECK(ResetEvent(compat_worker_test_application_published) && ResetEvent(cancel));
        thread = CreateThread(NULL, 0, compat_worker_test_apply_from_channel, &context, 0, NULL);
        COMPAT_WORKER_TEST_CHECK(thread != NULL);
        COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_application_published, INFINITE) == WAIT_OBJECT_0);
        COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_take(&wake));
        COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_read_io(token, 1, &ticket, NULL, 0, &size) == ERROR_INSUFFICIENT_BUFFER);
        COMPAT_WORKER_TEST_CHECK(size == sizeof(frame) + (i >= 12 ? sizeof(compat_vm_video_application) + sizeof(video_frame) : 0) && ticket);
        if (outcome < 4) COMPAT_WORKER_TEST_CHECK(SetEvent(cancel));
        else {
            /* Cancellation wakes the host, but the guest has the ICA lock
             * and records its final verdict before the host can finish. */
            if (simultaneous) { host_ica_lock(); COMPAT_WORKER_TEST_CHECK(SetEvent(cancel)); }
            COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_ack_io(token, 1, ticket,
                outcome == 4 ? ERROR_SUCCESS : ERROR_WRITE_FAULT));
            if (simultaneous) host_ica_unlock();
        }
        COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
        COMPAT_WORKER_TEST_CHECK(context.error == (DWORD)(outcome < 4 ? ERROR_OPERATION_ABORTED :
            outcome == 4 ? ERROR_SUCCESS : ERROR_WRITE_FAULT));
        COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_read_io(token, 1, &ticket, NULL, 0, &size) == ERROR_NOT_FOUND);
        operation.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_text_dispatch(context.text, &operation, &reply));
        COMPAT_WORKER_TEST_CHECK(reply.state.x == (outcome == 4 ? 1 : 0));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_text_pending(context.text));
        /* Every failed publication released its candidate for the next one. */
        operation.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_text_dispatch(context.text, &operation, &reply));
        operation.operation = COMPAT_CONSOLE_IO_PUBLICATION_ABORT;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_text_dispatch(context.text, &operation, &reply));
        compat_vm_io_finish(context.io);
        compat_vm_io_destroy(context.io);
        compat_vm_text_destroy(context.text);
        CloseHandle(thread);
    }
    {
        HANDLE stopped[4] = {cancel, NULL, NULL, NULL};
        uint64_t ticket = 0;
        uint32_t size;
        COMPAT_WORKER_TEST_CHECK(SetEvent(cancel));
        COMPAT_WORKER_TEST_CHECK(compat_vm_application_publish(request, &(compat_vm_text_publication){"frame", 6}, stopped) == ERROR_OPERATION_ABORTED);
        COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_read_io(token, 1, &ticket, NULL, 0, &size) == ERROR_NOT_FOUND);
        stopped[0] = INVALID_HANDLE_VALUE;
        COMPAT_WORKER_TEST_CHECK(compat_vm_application_publish(request, &(compat_vm_text_publication){"frame", 6}, stopped) == ERROR_INVALID_HANDLE);
    }
    CloseHandle(compat_worker_test_application_published); compat_worker_test_application_published = NULL;
    CloseHandle(cancel);
}
static void compat_worker_test_io_tests(uint64_t token, compat_vm_continuation *request)
{
    unsigned char bytes[] = {1, 2, 3}, copy[3] = {0};
    compat_vm_text_publication view = {bytes, sizeof(bytes)};
    uint64_t ticket, query = 0, next;
    uint32_t size;
    HANDLE ready, unused, thread;
    compat_vm_wake_identity wake;
    const compat_vm_completion terminal = {0, 1, 0};
    compat_worker_test_io_wait_context context;
    compat_vm_bridge_result bridge;
    uint32_t descriptor[7] = {0};
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_post_io(request, &view, &ticket, &ready));
    bytes[0] = 9; /* producer storage is not the retained guest job */
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 1 && wake.generation == 11);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(ready, 0) == WAIT_TIMEOUT);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_complete(request, &terminal) == ERROR_BUSY);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_post_io(request, &view, &next, &unused) == ERROR_BUSY);
    COMPAT_WORKER_TEST_CHECK(!next && !unused);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_read_io(token, 2, &query, NULL, 0, &size) == ERROR_ACCESS_DENIED);
    COMPAT_WORKER_TEST_CHECK(!query && !size);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_read_io(token, 1, &query, NULL, 0, &size) == ERROR_INSUFFICIENT_BUFFER);
    COMPAT_WORKER_TEST_CHECK(query == ticket && size == sizeof(bytes));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_read_io(token, 1, &query, copy, sizeof(copy), &size));
    COMPAT_WORKER_TEST_CHECK(copy[0] == 1 && copy[1] == 2 && copy[2] == 3);
    memcpy(descriptor, &token, sizeof(token));
    memcpy(compat_worker_test_guest_memory, descriptor, sizeof(descriptor));
    compat_vm_bridge_bop(14, 0, 0, 0, 0, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(14, 0, 0, 0, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_INVALID_FUNCTION && !bridge.serial_low && !bridge.serial_high);
    compat_vm_bridge_bop(9, 0, sizeof(descriptor), 1, 0, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(9, 0, sizeof(descriptor), 2, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(9, 0, sizeof(descriptor), 1, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_INSUFFICIENT_BUFFER);
    memcpy(descriptor, compat_worker_test_guest_memory, sizeof(descriptor));
    COMPAT_WORKER_TEST_CHECK(descriptor[2] == (uint32_t)ticket && descriptor[3] == (uint32_t)(ticket >> 32));
    COMPAT_WORKER_TEST_CHECK(descriptor[5] == sizeof(bytes));
    descriptor[4] = 255; /* Invalid destination must not acknowledge application. */
    memcpy(compat_worker_test_guest_memory, descriptor, sizeof(descriptor));
    compat_vm_bridge_bop(9, 0, sizeof(descriptor), 1, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_INVALID_ADDRESS);
    descriptor[4] = 128;
    memcpy(compat_worker_test_guest_memory, descriptor, sizeof(descriptor));
    compat_vm_bridge_bop(9, 0, sizeof(descriptor), 1, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(!bridge.status && compat_worker_test_guest_memory[128] == 1 && compat_worker_test_guest_memory[130] == 3);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(ready, 0) == WAIT_TIMEOUT); /* copying is not application */
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_finish_io(request, ticket, 0) == ERROR_IO_INCOMPLETE);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_ack_io(token, 2, ticket, 0) == ERROR_ACCESS_DENIED);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_ack_io(token, 1, ticket + 1, 0) == ERROR_NOT_FOUND);
    descriptor[6] = ERROR_WRITE_FAULT;
    memcpy(compat_worker_test_guest_memory, descriptor, sizeof(descriptor));
    compat_vm_bridge_bop(10, 0, sizeof(descriptor), 1, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(!bridge.status);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_ack_io(token, 1, ticket, 0) == ERROR_INVALID_STATE);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_finish_io(request, ticket, 0) == ERROR_WRITE_FAULT);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_post_io(request, &view, &next, &ready));
    COMPAT_WORKER_TEST_CHECK(next > ticket);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_ack_io(token, 1, ticket, 0) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_take(&wake));
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_finish_io(request, next, ERROR_CANCELLED) == ERROR_CANCELLED);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_ack_io(token, 1, next, 0) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_post_io(request, &view, &ticket, &ready));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_take(&wake));
    context.ready = ready; context.request = request; context.ticket = ticket;
    context.error = ERROR_IO_INCOMPLETE;
    thread = CreateThread(NULL, 0, compat_worker_test_finish_guest_io, &context, 0, NULL);
    COMPAT_WORKER_TEST_CHECK(thread != NULL);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_ack_io(token, 1, ticket, 0));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(context.error == ERROR_SUCCESS);
    CloseHandle(thread);
    compat_worker_test_provider_tests(request);
    compat_worker_test_application_tests(token, request);
}
static void compat_worker_test_continuation_tests(void)
{
    const compat_vm_completion terminal = {0, 19, 0}, reentry = {0, 0, 1};
    compat_vm_completion result;
    compat_vm_continuation *a, *b;
    compat_vm_bridge_result bridge;
    compat_vm_wake_identity wake;
    compat_worker_test_completion_context context = {0};
    compat_worker_test_io_wait_context io_context = {0};
    uint64_t one, two, after_reset;
    WORD irq;
    HANDLE thread;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_invalidated(NULL));
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_begin(1, &one, &a) == ERROR_NOT_READY && !one && !a);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_ready());
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 11));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(2, 22));
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_begin(99, &one, &a) == ERROR_NOT_FOUND && !one && !a);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_begin(1, &one, &a));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_begin(2, &two, &b) && two > one);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(a), 0) == WAIT_TIMEOUT);
    compat_vm_continuation_retire(1, 10); /* another generation cannot cancel */
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(a), 0) == WAIT_TIMEOUT);
    compat_worker_test_io_tests(one, a);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(one, 1, &result) == ERROR_IO_INCOMPLETE);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(one, 2, &result) == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(8,
        (uint32_t)one, (uint32_t)(one >> 32), 1, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_IO_INCOMPLETE && !bridge.value && !bridge.serial_low);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_complete(b, &reentry));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_complete(a, &terminal));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(a), 0) == WAIT_TIMEOUT);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_complete(a, &terminal) == ERROR_INVALID_STATE);
    compat_vm_continuation_release(b); /* executor can leave before consumption */
    compat_vm_bridge_bop(8,
        (uint32_t)two, (uint32_t)(two >> 32), 2, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(!bridge.status && bridge.serial_low == 1);
    /* B's queued wake outlives both references to its continuation. */
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 2 && wake.generation == 22);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 1 && wake.generation == 11);
    compat_vm_bridge_bop(8,
        (uint32_t)one, (uint32_t)(one >> 32), 2, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(8,
        (uint32_t)one, (uint32_t)(one >> 32), 1, 0, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    compat_vm_bridge_bop(8,
        (uint32_t)one, (uint32_t)(one >> 32), 1, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(!bridge.status && bridge.value == 19);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(a), 0) == WAIT_OBJECT_0);
    compat_vm_bridge_bop(8,
        (uint32_t)one, (uint32_t)(one >> 32), 1, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_NOT_FOUND && !bridge.value && !bridge.serial_low);
    compat_vm_continuation_release(a); /* or after consumption */

    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_begin(1, &one, &context.request));
    COMPAT_WORKER_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),compat_vm_continuation_invalidated(context.request),
        GetCurrentProcess(),&context.resume,SYNCHRONIZE,FALSE,0));
    thread = CreateThread(NULL, 0, compat_worker_test_complete_after_retirement, &context, 0, NULL);
    COMPAT_WORKER_TEST_CHECK(thread != NULL);
    compat_vm_bridge_bop(5, 11, 0, 1, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(!bridge.status);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 12));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(context.error == ERROR_OPERATION_ABORTED);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(one, 1, &result) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    CloseHandle(thread);
    CloseHandle(context.resume);

    compat_vm_continuation *older;
    uint64_t old_id;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_begin(2, &old_id, &older));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_begin(1, &one, &a));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_begin(2, &two, &b));
    /* Retire B with an unacknowledged frame while A remains runnable. */
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_post_io(b, &(compat_vm_text_publication){"frame", 6},
        &io_context.ticket, &io_context.ready));
    io_context.request = b;
    thread = CreateThread(NULL, 0, compat_worker_test_finish_guest_io, &io_context, 0, NULL);
    COMPAT_WORKER_TEST_CHECK(thread && WaitForSingleObject(thread, 0) == WAIT_TIMEOUT);
    /* B has a second task completing during retirement. A must remain independent. */
    uint64_t racing;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_begin(2, &racing, &context.request));
    context.error = ERROR_SUCCESS;
    context.resume = CreateEventW(NULL, FALSE, FALSE, NULL);
    COMPAT_WORKER_TEST_CHECK(context.resume != NULL);
    compat_worker_test_completion_thread = CreateThread(NULL, 0, compat_worker_test_complete_after_retirement, &context, 0, NULL);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_completion_thread != NULL);
    compat_worker_test_completion_gate = context.resume;
    compat_vm_bridge_bop(5, 22, 0, 2, 1, &bridge);
    if (context.error != ERROR_OPERATION_ABORTED)
        fprintf(stderr, "retiring VM completion returned %lu\n", context.error);
    COMPAT_WORKER_TEST_CHECK(!compat_worker_test_completion_gate && context.error == ERROR_OPERATION_ABORTED);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(racing, 2, &result) == ERROR_NOT_FOUND);
    CloseHandle(compat_worker_test_completion_thread);
    CloseHandle(context.resume);
    COMPAT_WORKER_TEST_CHECK(!bridge.status && WaitForSingleObject(io_context.ready, 0) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(old_id, 2, &result) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(older), 0) == WAIT_OBJECT_0);
    compat_vm_continuation_abandon(older);
    compat_vm_continuation_release(older);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(thread, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(io_context.error == ERROR_OPERATION_ABORTED);
    CloseHandle(thread);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_ack_io(two, 2, io_context.ticket, 0) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(one, 1, &result) == ERROR_IO_INCOMPLETE);
    compat_vm_continuation_release(b);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(2, 23));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_begin(2, &two, &b));
    /* Failed notification must not expose a completed result. */
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_close());
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_complete(b, &terminal) == ERROR_NOT_READY);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(two, 2, &result) == ERROR_IO_INCOMPLETE);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_open(&irq));
    compat_vm_bridge_bop(3, 0, 0, 0, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(!bridge.status);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(a), 0) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_vm_continuation_invalidated(b), 0) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_complete(a, &terminal) == ERROR_OPERATION_ABORTED);
    compat_vm_continuation_release(a);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_complete(b, &terminal) == ERROR_OPERATION_ABORTED);
    compat_vm_continuation_release(b);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(two, 2, &result) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 13));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_begin(1, &after_reset, &a) && after_reset > two);
    io_context.request = a;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_post_io(a, &(compat_vm_text_publication){"retirement", 11},
        &io_context.ticket, &io_context.ready));
    thread = CreateThread(NULL, 0, compat_worker_test_finish_guest_io, &io_context, 0, NULL);
    COMPAT_WORKER_TEST_CHECK(thread != NULL);
    compat_vm_bridge_bop(3, 0, 0, 0, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(!bridge.status);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(io_context.error == ERROR_OPERATION_ABORTED);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_ack_io(after_reset, 1, io_context.ticket, 0) == ERROR_NOT_FOUND);
    CloseHandle(thread);
    compat_vm_continuation_release(a);
}
/* Production executor ownership with real threadpool/continuation/provider.
 * Only broker/launcher boundaries are substituted here. */
static HANDLE compat_worker_test_executor_started, compat_worker_test_executor_release, compat_worker_test_executor_retiring, compat_worker_test_executor_retire_release;
static LONG compat_worker_test_executor_freed, compat_worker_test_executor_retired;
static BOOL compat_worker_test_executor_hold_retirement;
static DWORD compat_worker_test_executor_register_error;
static void *compat_worker_test_executor_input[3]; /* Borrow only while the fixture holds execution. */
DWORD ntvdm_exe_vm_host_register(ntvdm_exe_vm_host *host, uint64_t vm, uint64_t token,
    compat_vm_io *io, common_protocol_frontend_location *location)
{
    COMPAT_WORKER_TEST_CHECK(host && token && io && compat_vm_io_ready(io));
    COMPAT_WORKER_TEST_CHECK(compat_vm_io_ready(io) == compat_vm_io_input(io)->ready);
    COMPAT_WORKER_TEST_CHECK(vm > 0 && vm < 3);
    if (compat_worker_test_executor_register_error) {
        if (compat_worker_test_executor_register_error == ERROR_BROKEN_PIPE) {
            location->vm = vm;
            location->incarnation = token; host->id=*location;
        }
        return compat_worker_test_executor_register_error;
    }
    compat_worker_test_executor_input[vm] = io;
    location->vm = vm; location->incarnation = token; host->id=*location;
    return 0;
}
DWORD ntvdm_exe_mvdm_vm_command_execute(compat_vm_continuation *request, compat_command_launch *launch,
    ntvdm_exe_vm_host *host, const common_protocol_frontend_location *location, DWORD *code)
{
    HANDLE waits[2] = {compat_worker_test_executor_release, compat_vm_continuation_invalidated(request)};
    DWORD status;
    COMPAT_WORKER_TEST_CHECK(host && host->id.incarnation==location->incarnation && launch && location->incarnation);
    COMPAT_WORKER_TEST_CHECK(ReleaseSemaphore(compat_worker_test_executor_started, 1, NULL));
    status = WaitForMultipleObjects(2, waits, FALSE, 10000);
    COMPAT_WORKER_TEST_CHECK(status == WAIT_OBJECT_0 || status == WAIT_OBJECT_0 + 1);
    *code = (DWORD)location->vm;
    return status == WAIT_OBJECT_0 ? 0 : ERROR_OPERATION_ABORTED;
}
DWORD ntvdm_exe_vm_host_retire(ntvdm_exe_vm_host *host, const common_protocol_frontend_location *location)
{
    COMPAT_WORKER_TEST_CHECK(host && host->id.incarnation==location->incarnation && location->incarnation);
    if (compat_worker_test_executor_hold_retirement) {
        COMPAT_WORKER_TEST_CHECK(SetEvent(compat_worker_test_executor_retiring));
        COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_executor_retire_release, 10000) == WAIT_OBJECT_0);
    }
    InterlockedIncrement(&compat_worker_test_executor_retired);
    return 0;
}
void compat_command_launch_destroy(compat_command_launch *launch)
{ COMPAT_WORKER_TEST_CHECK(launch == (compat_command_launch *)1); InterlockedIncrement(&compat_worker_test_executor_freed); }
static DWORD WINAPI compat_worker_test_close_executor(void *context)
{ return compat_vm_rundown_close(ntvdm_exe_mvdm_vm_executor_rundown(context)); }
static compat_vm_text *compat_worker_test_executor_text(void)
{
    struct { compat_vm_text_header h; BYTE cells[4]; } frame = {
        {2, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7, 'B', 7}};
    compat_vm_text *text;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_text_create(&frame, sizeof(frame), &text));
    return text;
}
static void compat_worker_test_executor_input_bop_tests(ntvdm_exe_mvdm_vm_executor *executor, uint64_t token)
{
    compat_vm_bridge_result bridge;
    compat_console_io_input received[4];
    compat_console_io_request q = {0}; compat_console_io_reply r = {0};
    HANDLE cancel[4] = {0};
    unsigned i;
    compat_vm_bridge_bop(11, 0, 28, 1, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_NOT_READY);
    compat_worker_exit_rundown = ntvdm_exe_mvdm_vm_executor_rundown(executor);
    /* The retired translated-event selector must not consume guest input. */
    compat_vm_bridge_bop(16, 0, 32, 1, 1, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_INVALID_FUNCTION);
    compat_vm_bridge_bop(16, 0, 32, 1, 0, &bridge);
    COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(compat_worker_test_executor_input[1], FALSE));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(compat_worker_test_executor_input[2], FALSE));
    r.data = (uint8_t *)received;
    {
        uint32_t mouse[7] = {(uint32_t)token, (uint32_t)(token >> 32), 3, 1, 4, 9, 3};
        memcpy(compat_worker_test_guest_memory, mouse, sizeof(mouse));
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_mouse_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 2, 0, 28) == ERROR_NOT_FOUND);
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_mouse_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 24) == ERROR_INVALID_PARAMETER);
        compat_vm_bridge_bop(13, 0, 28, 1, 1, &bridge);
        COMPAT_WORKER_TEST_CHECK(!bridge.status);
        memset(compat_worker_test_guest_memory, 0xff, sizeof(compat_worker_test_guest_memory));
        q.operation = COMPAT_CONSOLE_IO_READ_INPUT; q.state.count = 2;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(compat_worker_test_executor_input[1], cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 1 && received[0].type == MOUSE_EVENT);
        COMPAT_WORKER_TEST_CHECK(received[0].event.mouse.x == 4 && received[0].event.mouse.y == 9 && received[0].event.mouse.buttons == 1 &&
            received[0].event.mouse.control == SHIFT_PRESSED && received[0].event.mouse.flags == 0);
        COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(compat_worker_test_executor_input[2], FALSE));
        mouse[6] = 0x7f; /* BIOS modifiers and all three lock toggles. */
        memcpy(compat_worker_test_guest_memory, mouse, sizeof(mouse));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_mouse_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(compat_worker_test_executor_input[1], cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 1 && received[0].event.mouse.control ==
            (SHIFT_PRESSED | LEFT_CTRL_PRESSED | LEFT_ALT_PRESSED |
             CAPSLOCK_ON | NUMLOCK_ON | SCROLLLOCK_ON));
        mouse[6] = 0x0c007c; /* Right Ctrl/Alt, three locks, no left side. */
        memcpy(compat_worker_test_guest_memory, mouse, sizeof(mouse));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_mouse_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(compat_worker_test_executor_input[1], cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 1 && received[0].event.mouse.control ==
            (RIGHT_CTRL_PRESSED | RIGHT_ALT_PRESSED | CAPSLOCK_ON | NUMLOCK_ON | SCROLLLOCK_ON));
        mouse[0] ^= 0x80000000;
        memcpy(compat_worker_test_guest_memory, mouse, sizeof(mouse));
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_mouse_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_NOT_FOUND);
    }
    {
        uint32_t bios[7] = {(uint32_t)token, (uint32_t)(token >> 32), 0x1e,
            1, 0x1e61, 0, 0};
        memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 27) == ERROR_INVALID_PARAMETER);
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 250, 28) == ERROR_INVALID_ADDRESS);
        compat_vm_bridge_bop(11, 0, 28, 1, 0, &bridge);
        COMPAT_WORKER_TEST_CHECK(bridge.status == ERROR_ACCESS_DENIED);
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 2, 0, 28) == ERROR_NOT_FOUND);
        for (i = 2; i < 7; ++i) {
            uint32_t saved = bios[i];
            bios[i] = UINT32_MAX; memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
            COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_INVALID_DATA);
            bios[i] = saved;
        }
        bios[4] = 0; memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_NO_UNICODE_TRANSLATION);
        COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(compat_worker_test_executor_input[1], FALSE));
        bios[4] = 0x1e61; memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        compat_vm_bridge_bop(11, 0, 28, 1, 1, &bridge);
        COMPAT_WORKER_TEST_CHECK(!bridge.status);
        /* A release must use this accepted make, not a second translation.
         * Its current BIOS flags may differ from those of the original make. */
        bios[3] = 0; bios[4] = 0; bios[5] = 0x170; bios[6] = 8;
        memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 2, 0, 28) == ERROR_NOT_FOUND);
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_NOT_FOUND);
        memset(compat_worker_test_guest_memory, 0xff, sizeof(compat_worker_test_guest_memory));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(compat_worker_test_executor_input[1], cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 2);
        COMPAT_WORKER_TEST_CHECK(received[0].event.key.key_down == 1 && received[0].event.key.repeat == 1);
        COMPAT_WORKER_TEST_CHECK(received[0].event.key.virtual_key == 'A' && received[0].event.key.scan == 0x1e);
        COMPAT_WORKER_TEST_CHECK(received[0].event.key.character == 'a' && !received[0].event.key.control);
        COMPAT_WORKER_TEST_CHECK(!received[1].event.key.key_down && received[1].event.key.repeat == 1 && !received[1].event.key.character);
        COMPAT_WORKER_TEST_CHECK(received[1].event.key.virtual_key == 'A' && received[1].event.key.scan == 0x1e);
        COMPAT_WORKER_TEST_CHECK(received[1].event.key.control == (LEFT_CTRL_PRESSED | RIGHT_ALT_PRESSED |
            CAPSLOCK_ON | NUMLOCK_ON | SCROLLLOCK_ON));
        COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(compat_worker_test_executor_input[1], FALSE));
        /* The E0 prefix is part of physical identity, even when BIOS
         * translation produces the same native scan for both keys. */
        bios[3] = 1; bios[4] = 0x1e61; bios[5] = bios[6] = 0;
        bios[2] = 0x1e; memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
        bios[2] = 0x9e; memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
        bios[3] = 0; bios[4] = 0;
        memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_NOT_FOUND);
        bios[2] = 0x1e; memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
        q.state.count = 4;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(compat_worker_test_executor_input[1], cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 4);
        COMPAT_WORKER_TEST_CHECK(received[0].event.key.key_down && !received[0].event.key.control);
        COMPAT_WORKER_TEST_CHECK(received[1].event.key.key_down && received[1].event.key.control == ENHANCED_KEY);
        COMPAT_WORKER_TEST_CHECK(!received[2].event.key.key_down && received[2].event.key.control == ENHANCED_KEY);
        COMPAT_WORKER_TEST_CHECK(!received[3].event.key.key_down && !received[3].event.key.control);
        /* A BIOS-only character is not another make of the already released
         * Alt key. It reconstructs a complete native pair atomically. */
        bios[2] = 0; bios[3] = 2; bios[4] = 'a';
        memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(compat_worker_test_executor_input[1], cancel, &q, &r));
        COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 2);
        COMPAT_WORKER_TEST_CHECK(received[0].event.key.key_down && !received[1].event.key.key_down);
        COMPAT_WORKER_TEST_CHECK(received[0].event.key.character == 'a' && received[1].event.key.character == 'a');
        bios[2] = 0x38;
        memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_INVALID_DATA);
        bios[3] = 0; bios[4] = 0;
        memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
        COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_NOT_FOUND);
        {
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
                memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
                COMPAT_WORKER_TEST_CHECK(!compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
                bios[3] = 0; bios[5] = modifiers[i][2]; bios[6] = modifiers[i][3];
                memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
                COMPAT_WORKER_TEST_CHECK(!compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
                COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(compat_worker_test_executor_input[1], cancel, &q, &r));
                COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 2);
                COMPAT_WORKER_TEST_CHECK(received[0].event.key.key_down && received[0].event.key.virtual_key == modifiers[i][1]);
                COMPAT_WORKER_TEST_CHECK(received[0].event.key.scan == (modifiers[i][0] & 127) && !received[0].event.key.character);
                COMPAT_WORKER_TEST_CHECK(received[0].event.key.control == modifiers[i][4]);
                COMPAT_WORKER_TEST_CHECK(!received[1].event.key.key_down && received[1].event.key.virtual_key == modifiers[i][1]);
                COMPAT_WORKER_TEST_CHECK(received[1].event.key.control == (modifiers[i][4] & ENHANCED_KEY));
            }
            bios[2] = 0x1e; bios[5] = bios[6] = 0;
        }
        {
            KEY_EVENT_RECORD filler = {TRUE, 1, 'B', 0x30, {'b'}, 0};
            /* A rejected make must not invent a later release. Conversely,
             * backpressure on release must retain the accepted make. */
            for (i = 0; i < COMPAT_CONSOLE_IO_INPUT_CAPACITY; ++i)
                COMPAT_WORKER_TEST_CHECK(!compat_vm_input_keys(compat_vm_io_input(compat_worker_test_executor_input[1]), &filler, 1));
            bios[3] = 1; bios[4] = 0x1e61;
            memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
            COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_NOT_ENOUGH_MEMORY);
            bios[3] = 0; bios[4] = 0;
            memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
            COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_NOT_FOUND);
            q.state.count = 1;
            COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(compat_worker_test_executor_input[1], cancel, &q, &r));
            COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 1 && received[0].event.key.virtual_key == 'B');
            bios[2] = 0; bios[3] = 2; bios[4] = 'a';
            memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
            COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_NOT_ENOUGH_MEMORY);
            bios[2] = 0x1e;
            bios[3] = 1; bios[4] = 0x1e61;
            memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
            COMPAT_WORKER_TEST_CHECK(!compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
            bios[3] = 0; bios[4] = 0;
            memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
            COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_NOT_ENOUGH_MEMORY);
            for (i = 0; i < COMPAT_CONSOLE_IO_INPUT_CAPACITY; ++i) {
                COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(compat_worker_test_executor_input[1], cancel, &q, &r));
                COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 1);
                COMPAT_WORKER_TEST_CHECK(received[0].event.key.virtual_key == (uint32_t)(i + 1 == COMPAT_CONSOLE_IO_INPUT_CAPACITY ? 'A' : 'B'));
            }
            COMPAT_WORKER_TEST_CHECK(!compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28));
            COMPAT_WORKER_TEST_CHECK(compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), 1, 0, 28) == ERROR_NOT_FOUND);
            COMPAT_WORKER_TEST_CHECK(!compat_vm_io_dispatch(compat_worker_test_executor_input[1], cancel, &q, &r));
            COMPAT_WORKER_TEST_CHECK(r.result && r.state.count == 1 && !received[0].event.key.key_down);
            COMPAT_WORKER_TEST_CHECK(received[0].event.key.virtual_key == 'A' && !received[0].event.key.character);
            COMPAT_WORKER_TEST_CHECK(compat_worker_test_input_matches(compat_worker_test_executor_input[1], FALSE));
        }
    }
    compat_worker_exit_rundown = NULL;
}
static DWORD compat_worker_test_executor_send_make(ntvdm_exe_mvdm_vm_executor *executor, uint32_t vm, uint64_t token)
{
    uint32_t bios[7] = {(uint32_t)token, (uint32_t)(token >> 32), 0x1e, 1, 0x1e61, 0, 0};
    memcpy(compat_worker_test_guest_memory, bios, sizeof(bios));
    return compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), vm, 0, sizeof(bios));
}

static void compat_worker_test_executor_tests(void)
{
    ntvdm_exe_mvdm_vm_executor *executor;
    compat_vm_text *retained;
    uint64_t first, second, rejected;
    WORD irq;
    HANDLE closing;
    compat_vm_completion completion;
    compat_worker_test_executor_started = CreateSemaphoreW(NULL, 0, 2, NULL);
    compat_worker_test_executor_release = CreateEventW(NULL, TRUE, FALSE, NULL);
    compat_worker_test_executor_retiring = CreateEventW(NULL, TRUE, FALSE, NULL);
    compat_worker_test_executor_retire_release = CreateEventW(NULL, TRUE, FALSE, NULL);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_started && compat_worker_test_executor_release && compat_worker_test_executor_retiring && compat_worker_test_executor_retire_release);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 100));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(2, 101));
    COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_create(&executor));
    retained = compat_worker_test_executor_text();
    COMPAT_WORKER_TEST_CHECK(ntvdm_exe_mvdm_vm_executor_submit(executor, 3, (compat_command_launch *)1,
        retained, &rejected) == ERROR_NOT_FOUND && !rejected);
    COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        compat_worker_test_executor_text(), &first));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_executor_started, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        retained, &rejected) == ERROR_BUSY && !rejected);
    COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 2, (compat_command_launch *)1,
        compat_worker_test_executor_text(), &second));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_executor_started, 10000) == WAIT_OBJECT_0);
    compat_worker_test_executor_input_bop_tests(executor, first);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_send_make(executor, 0, first) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_send_make(executor, 2, first) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_send_make(executor, 1, second) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(first != second && !compat_worker_test_executor_send_make(executor, 1, first));
    COMPAT_WORKER_TEST_CHECK(!compat_worker_test_executor_send_make(executor, 2, second));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_send_make(executor, 1, UINT64_MAX) == ERROR_NOT_FOUND);
    /* Close cancels both commands but cannot return before broker retirement
     * joins their callbacks. No timeout/sleep drives the production protocol. */
    compat_worker_test_executor_hold_retirement = TRUE;
    closing = CreateThread(NULL, 0, compat_worker_test_close_executor, executor, 0, NULL);
    COMPAT_WORKER_TEST_CHECK(closing && WaitForSingleObject(compat_worker_test_executor_retiring, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(closing, 0) == WAIT_TIMEOUT);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_send_make(executor, 1, first) == ERROR_OPERATION_ABORTED);
    COMPAT_WORKER_TEST_CHECK(ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        retained, &rejected) == ERROR_OPERATION_ABORTED && !rejected);
    COMPAT_WORKER_TEST_CHECK(!compat_worker_test_executor_freed && !compat_worker_test_executor_retired);
    COMPAT_WORKER_TEST_CHECK(SetEvent(compat_worker_test_executor_retire_release));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(closing, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_freed == 2 && compat_worker_test_executor_retired == 2);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(first, 1, &completion) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(second, 2, &completion) == ERROR_NOT_FOUND);
    ntvdm_exe_mvdm_vm_executor_destroy(executor);
    compat_vm_text_destroy(retained); /* failed submissions did not consume it */
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_close());
    compat_vm_wake_reset();
    /* Normal task completion also closes input before retirement joins.
     * This case has neither executor close nor continuation cancellation. */
    COMPAT_WORKER_TEST_CHECK(ResetEvent(compat_worker_test_executor_retiring));
    COMPAT_WORKER_TEST_CHECK(ResetEvent(compat_worker_test_executor_retire_release));
    COMPAT_WORKER_TEST_CHECK(SetEvent(compat_worker_test_executor_release));
    compat_worker_test_application_published = CreateEventW(NULL, FALSE, FALSE, NULL);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_application_published != NULL);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_ready());
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 102));
    COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_create(&executor));
    COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        compat_worker_test_executor_text(), &first));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_executor_retiring, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_application_published, 0) == WAIT_TIMEOUT);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_send_make(executor, 1, first) == ERROR_OPERATION_ABORTED);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_send_make(executor, 2, first) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(SetEvent(compat_worker_test_executor_retire_release));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_application_published, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_consume(first, 1, &completion));
    COMPAT_WORKER_TEST_CHECK(!completion.error && completion.exit_code == 1);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_send_make(executor, 1, first) == ERROR_NOT_FOUND);
    ntvdm_exe_mvdm_vm_executor_destroy(executor);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_freed == 3 && compat_worker_test_executor_retired == 3);
    compat_worker_test_executor_hold_retirement = FALSE;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_close());
    compat_vm_wake_reset();
    CloseHandle(compat_worker_test_application_published); compat_worker_test_application_published = NULL;
    CloseHandle(closing); CloseHandle(compat_worker_test_executor_started); CloseHandle(compat_worker_test_executor_release);
    CloseHandle(compat_worker_test_executor_retiring); CloseHandle(compat_worker_test_executor_retire_release);
}

static void compat_worker_test_executor_registration_failure_tests(void)
{
    ntvdm_exe_mvdm_vm_executor *executor = (ntvdm_exe_mvdm_vm_executor *)1;
    compat_vm_completion completion;
    const DWORD errors[] = {ERROR_ACCESS_DENIED, ERROR_BROKEN_PIPE};
    LONG freed = compat_worker_test_executor_freed, retired = compat_worker_test_executor_retired;
    uint64_t token;
    unsigned i;
    WORD irq;
    COMPAT_WORKER_TEST_CHECK(ntvdm_exe_mvdm_vm_executor_create(NULL) == ERROR_INVALID_PARAMETER);
    for (i = 0; i < _countof(errors); ++i) {
        COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_open(&irq));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_ready());
        COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 501 + i));
        compat_worker_test_application_published = CreateEventW(NULL, TRUE, FALSE, NULL);
        COMPAT_WORKER_TEST_CHECK(compat_worker_test_application_published);
        COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_create(&executor));
        compat_worker_test_executor_register_error = errors[i];
        COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
            compat_worker_test_executor_text(), &token) && token);
        COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_application_published, 10000) == WAIT_OBJECT_0);
        COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_consume(token, 1, &completion));
        COMPAT_WORKER_TEST_CHECK(completion.error == errors[i] && !completion.exit_code);
        ntvdm_exe_mvdm_vm_executor_destroy(executor); /* Joins the completion producer. */
        COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_freed == freed + (LONG)i + 1);
        COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_retired == retired + (LONG)i); /* Only the partial registration needs rollback. */
        compat_worker_test_executor_register_error = 0;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_close());
        compat_vm_wake_reset();
        CloseHandle(compat_worker_test_application_published); compat_worker_test_application_published = NULL;
    }
}

static void compat_worker_test_returned_input_tests(void)
{
    compat_console_io_input keys[40] = {0}, output[40] = {0};
    uint32_t i;
    WORD irq;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 301));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(2, 302));
    for (i = 0; i < 40; ++i) {
        keys[i].type = KEY_EVENT; keys[i].event.key.key_down = !(i & 1);
        keys[i].event.key.repeat = (WORD)(i + 1); keys[i].event.key.character = (WORD)('a' + i);
    }
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_return_input(1, 300, keys, 40) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_return_input(1, 301, keys, 40));
    host_ica_lock();
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_read_input(2, 302, output, TRUE) == ERROR_NO_MORE_ITEMS);
    for (i = 0; i < 15; ++i) {
        COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_read_input(1, 301, &output[i], FALSE));
        COMPAT_WORKER_TEST_CHECK(!memcmp(&keys[i], &output[i], sizeof(*keys)));
        COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_read_input(1, 301, &output[i], TRUE));
    }
    COMPAT_WORKER_TEST_CHECK(!memcmp(keys, output, 15 * sizeof(*keys)));
    host_ica_unlock();
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_return_input(1, 301, keys, 2));
    host_ica_lock();
    for (i = 0; i < 27; ++i)
        COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_read_input(1, 301, &output[i], TRUE));
    COMPAT_WORKER_TEST_CHECK(!memcmp(keys + 15, output, 25 * sizeof(*keys)));
    COMPAT_WORKER_TEST_CHECK(!memcmp(keys, output + 25, 2 * sizeof(*keys)));
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_read_input(1, 301, output, TRUE) == ERROR_NO_MORE_ITEMS);
    host_ica_unlock();
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_return_input(1, 301, keys, 40));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_retire(1, 301));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 303));
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_return_input(1, 301, keys, 1) == ERROR_NOT_FOUND);
    host_ica_lock();
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_read_input(1, 301, output, TRUE) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_read_input(1, 303, output, TRUE) == ERROR_NO_MORE_ITEMS);
    host_ica_unlock();
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_return_input(1, 303, keys, 40));
    compat_vm_wake_reset();
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 304));
    host_ica_lock();
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_read_input(1, 304, output, TRUE) == ERROR_NO_MORE_ITEMS);
    host_ica_unlock();
    {
        uint32_t descriptor[3] = {304, 0, 437};
        compat_vm_bridge_result result;
        ZeroMemory(keys, sizeof(keys));
        keys[0].type = keys[1].type = KEY_EVENT;
        keys[0].event.key.key_down = 1; keys[0].event.key.repeat = 20;
        keys[0].event.key.character = 'z'; keys[0].event.key.scan = 0x2c; keys[0].event.key.virtual_key = 'Z';
        keys[1].event.key.repeat = 1; keys[1].event.key.scan = 0x2c; keys[1].event.key.virtual_key = 'Z';
        COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_return_input(1, 304, keys, 2));
        memcpy(compat_worker_test_guest_memory, descriptor, sizeof(descriptor));
        compat_vm_bridge_bop(12, 0, 12, 1, 0, &result);
        COMPAT_WORKER_TEST_CHECK(result.status == ERROR_ACCESS_DENIED);
        compat_vm_bridge_bop(12, 0, 11, 1, 1, &result);
        COMPAT_WORKER_TEST_CHECK(result.status == ERROR_INVALID_PARAMETER);
        compat_vm_bridge_bop(12, 0, 12, 2, 1, &result);
        COMPAT_WORKER_TEST_CHECK(result.status == ERROR_NOT_FOUND);
        compat_vm_bridge_bop(12, 0, 12, 1, 1, &result);
        COMPAT_WORKER_TEST_CHECK(!result.status && result.value == 0x2c7a && result.serial_low == 20);
        compat_vm_bridge_bop(12, 0, 12, 1, 1, &result);
        COMPAT_WORKER_TEST_CHECK(result.status == ERROR_NO_MORE_ITEMS); /* Release is not another char. */
        keys[0].event.key.character = 0; keys[0].event.key.scan = 0x3b; keys[0].event.key.virtual_key = VK_F1;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_return_input(1, 304, keys, 1));
        compat_vm_bridge_bop(12, 0, 12, 1, 1, &result);
        COMPAT_WORKER_TEST_CHECK(!result.status && result.value == 0x3b00 && result.serial_low == 20);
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
                    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_return_input(1, 304, keys, 1));
                    compat_vm_bridge_bop(12, 0, 12, 1, 1, &result);
                    COMPAT_WORKER_TEST_CHECK(!result.status && result.value == (DWORD)((scans[mode] + key) << 8)
                        && result.serial_low == 20);
                }
            }
            keys[0].event.key.control = 0;
        }
        keys[0].event.key.character = 0x4e00;
        COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_return_input(1, 304, keys, 1));
        compat_vm_bridge_bop(12, 0, 12, 1, 1, &result);
        COMPAT_WORKER_TEST_CHECK(result.status == ERROR_NO_UNICODE_TRANSLATION);
        host_ica_lock();
        COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_read_input(1, 304, output, FALSE));
        host_ica_unlock();
        COMPAT_WORKER_TEST_CHECK(output[0].event.key.character == 0x4e00 && output[0].event.key.repeat == 20);
    }
    compat_vm_wake_reset();
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_close());
}

static void compat_worker_test_executor_reuse_tests(void)
{
    ntvdm_exe_mvdm_vm_executor *executor;
    uint64_t old_token, new_token, peer, serial;
    compat_vm_completion completion;
    WORD irq;
    compat_console_io_input returned;
    compat_vm_wake_identity wake;
    compat_worker_test_executor_freed = compat_worker_test_executor_retired = 0;
    compat_worker_test_executor_started = CreateSemaphoreW(NULL, 0, 2, NULL);
    compat_worker_test_executor_release = CreateEventW(NULL, TRUE, FALSE, NULL);
    compat_worker_test_executor_retiring = CreateEventW(NULL, TRUE, FALSE, NULL);
    compat_worker_test_executor_retire_release = CreateEventW(NULL, TRUE, FALSE, NULL);
    compat_worker_test_application_published = CreateEventW(NULL, FALSE, FALSE, NULL);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_started && compat_worker_test_executor_release && compat_worker_test_executor_retiring &&
        compat_worker_test_executor_retire_release && compat_worker_test_application_published);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_ready());
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 201));
    COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_create(&executor));
    COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        compat_worker_test_executor_text(), &old_token));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_executor_started, 10000) == WAIT_OBJECT_0);
    compat_worker_test_executor_hold_retirement = TRUE;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_retire(1, 201));
    compat_vm_continuation_retire(1, 201);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_executor_retiring, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 202));
    COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        compat_worker_test_executor_text(), &new_token));
    COMPAT_WORKER_TEST_CHECK(new_token != old_token);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_send_make(executor, 1, old_token) == ERROR_OPERATION_ABORTED);
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_executor_started, 0) == WAIT_TIMEOUT);
    /* The old callback stays blocked. Only VM 2 may run and recover its key. */
    compat_worker_test_executor_hold_retirement = FALSE;
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(2, 203));
    COMPAT_WORKER_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 2, (compat_command_launch *)1, compat_worker_test_executor_text(), &peer));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_executor_started, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(!compat_worker_test_executor_send_make(executor, 2, peer));
    COMPAT_WORKER_TEST_CHECK(SetEvent(compat_worker_test_executor_release));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_application_published, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 2 && wake.generation == 203);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_consume(peer, 2, &completion));
    COMPAT_WORKER_TEST_CHECK(!completion.error && completion.exit_code == 2 && compat_worker_test_executor_freed == 1 && compat_worker_test_executor_retired == 1);
    host_ica_lock();
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_read_input(2, 203, &returned, TRUE) && returned.event.key.character == 'a');
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_read_input(2, 203, &returned, TRUE) == ERROR_NO_MORE_ITEMS);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_snapshot(&serial));
    host_ica_unlock();
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_acknowledge(serial));
    compat_worker_test_eoi(15, 0);
    COMPAT_WORKER_TEST_CHECK(ResetEvent(compat_worker_test_executor_release));
    COMPAT_WORKER_TEST_CHECK(SetEvent(compat_worker_test_executor_retire_release));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_executor_started, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(!compat_worker_test_executor_send_make(executor, 1, new_token));
    COMPAT_WORKER_TEST_CHECK(SetEvent(compat_worker_test_executor_release));
    COMPAT_WORKER_TEST_CHECK(WaitForSingleObject(compat_worker_test_application_published, 10000) == WAIT_OBJECT_0);
    COMPAT_WORKER_TEST_CHECK(compat_vm_continuation_consume(old_token, 1, &completion) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_continuation_consume(new_token, 1, &completion));
    COMPAT_WORKER_TEST_CHECK(!completion.error && completion.exit_code == 1);
    ntvdm_exe_mvdm_vm_executor_destroy(executor);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_executor_freed == 3 && compat_worker_test_executor_retired == 3);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_close());
    compat_vm_wake_reset();
    CloseHandle(compat_worker_test_application_published); compat_worker_test_application_published = NULL;
    CloseHandle(compat_worker_test_executor_started); CloseHandle(compat_worker_test_executor_release);
    CloseHandle(compat_worker_test_executor_retiring); CloseHandle(compat_worker_test_executor_retire_release);
}

int main(void)
{
    WORD irq;
    uint64_t first;
    compat_vm_bridge_result result = {123, 456, 789, 0};
    compat_vm_wake_identity wake;
    COMPAT_WORKER_TEST_CHECK(!compat_worker_termination_bind(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    COMPAT_WORKER_TEST_CHECK(compat_worker_termination_bind(host_applClose));
    COMPAT_WORKER_TEST_CHECK(compat_worker_termination_bind(host_applClose));
    COMPAT_WORKER_TEST_CHECK(!compat_worker_termination_bind(virtual_device_trap) &&
        GetLastError()==ERROR_ALREADY_INITIALIZED);
    InitializeCriticalSection(&compat_worker_test_ica);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_services_initialize(&BIOS[COMPAT_VM_DEVICE_BOP]) && GetLastError() == ERROR_INVALID_STATE);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_services_initialize(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    BIOS[0xb1] = virtual_device_trap;
    BIOS[0xb2] = compat_worker_test_illegal_bop;
    COMPAT_WORKER_TEST_CHECK(compat_vm_services_initialize(&BIOS[COMPAT_VM_DEVICE_BOP]));
    COMPAT_WORKER_TEST_CHECK(compat_vm_services_initialize(&BIOS[COMPAT_VM_DEVICE_BOP]));
    compat_worker_test_eax = 3;
    BIOS[0xb1]();
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_original_bop_calls == 1 && compat_worker_test_eax == 3 && !compat_worker_test_cpu_carry);
    BIOS[0xb2]();
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_eax == ERROR_ACCESS_DENIED && compat_worker_test_cpu_carry && compat_worker_test_original_bop_calls == 1);
    compat_worker_test_cpu_pe = 1;
    compat_worker_test_cpu_vm = 1;
    BIOS[0xb2]();
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_eax == ERROR_ACCESS_DENIED && compat_worker_test_original_bop_calls == 1);
    compat_worker_test_cpu_vm = 0;
    compat_worker_test_cpu_cpl = 3;
    BIOS[0xb2]();
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_eax == ERROR_ACCESS_DENIED && compat_worker_test_original_bop_calls == 1);
    compat_worker_test_cpu_cpl = 0;
    compat_worker_test_ecx = 0x11223344;
    BIOS[0xb2]();
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_ecx == 0x11223344 && compat_worker_test_eax == ERROR_INVALID_FUNCTION && !compat_worker_test_edx && !compat_worker_test_esi && compat_worker_test_cpu_carry && compat_worker_test_original_bop_calls == 1);
    SetLastError(ERROR_SUCCESS);
    ClearInstanceDataMarking();
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_stop_calls == 1 && compat_worker_test_stop_code == ERROR_CALL_NOT_IMPLEMENTED);
    COMPAT_WORKER_TEST_CHECK(GetLastError() == ERROR_CALL_NOT_IMPLEMENTED);
    compat_vm_bridge_bop(0, 0, 0, 0, 0, &result);
    COMPAT_WORKER_TEST_CHECK(result.status == ERROR_ACCESS_DENIED && !compat_worker_test_owner);
    compat_vm_bridge_bop(99, 0, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(result.status == ERROR_INVALID_FUNCTION && !compat_worker_test_owner);
    compat_vm_bridge_bop(0, 0, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(!result.status && result.value == 15);
    compat_vm_bridge_bop(1, 0, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(result.status == ERROR_NOT_READY);
    compat_vm_bridge_bop(1, 1, 1, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(result.status == ERROR_INVALID_PARAMETER);
    compat_vm_bridge_bop(248, 0, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(result.status == ERROR_INVALID_FUNCTION && !result.serial_low);
    compat_vm_bridge_bop(249, 0, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(result.status == ERROR_INVALID_FUNCTION && !result.serial_low);
    compat_vm_bridge_bop(4, 11, 0, 1, 1, &result);
    compat_guest_memory_cpu_access_current()->ica_lock();
    COMPAT_WORKER_TEST_CHECK(!result.status && !compat_vm_wake_publish(1, 11));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_snapshot(&first));
    compat_guest_memory_cpu_access_current()->ica_unlock();
    compat_vm_bridge_bop(2, 0, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(!result.status && result.serial_low == (uint32_t)first);
    compat_vm_bridge_bop(6, (uint32_t)first, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(!result.status && result.value == 1 && result.serial_low == 11);
    compat_vm_bridge_bop(6, (uint32_t)first + 1, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(result.status == ERROR_INVALID_DATA);
    compat_vm_bridge_bop(6, (uint32_t)first, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(result.status == ERROR_NO_MORE_ITEMS);
    compat_vm_bridge_bop(5, 11, 0, 1, 1, &result);
    COMPAT_WORKER_TEST_CHECK(!result.status);
    compat_vm_bridge_bop(3, 0, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(!result.status && !compat_worker_test_owner);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_ready());
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_register(1, 11));
    compat_guest_memory_cpu_access_current()->ica_lock();
    COMPAT_WORKER_TEST_CHECK(!compat_vm_wake_publish(1, 11));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_snapshot(&first));
    compat_guest_memory_cpu_access_current()->ica_unlock();
    compat_vm_bridge_bop(3, 0, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(!result.status && !compat_worker_test_owner);
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_retire(1, 11) == ERROR_NOT_FOUND);
    COMPAT_WORKER_TEST_CHECK(compat_vm_wake_register(1, 23) == ERROR_NOT_READY);
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_WORKER_TEST_CHECK(!compat_vm_notification_ready());
    compat_vm_bridge_bop(3, 0, 0, 0, 1, &result);
    COMPAT_WORKER_TEST_CHECK(!result.status && !compat_worker_test_owner);
    COMPAT_WORKER_TEST_CHECK(!compat_worker_test_depth);
    compat_worker_test_continuation_tests();
    compat_worker_test_executor_tests();
    compat_worker_test_executor_reuse_tests();
    compat_worker_test_executor_registration_failure_tests();
    compat_worker_test_returned_input_tests();
    DeleteCriticalSection(&compat_worker_test_ica);
    printf("PASS %ld executor, provider and BOP contract assertions\n", compat_worker_test_assertions);
    return 0;
}
