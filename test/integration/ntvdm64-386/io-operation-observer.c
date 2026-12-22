/* Diagnostic-only wrapper around the unchanged production VM I/O owner. */
#define mvdm_vm_input_keys original_vm_io_keys
#include "compat/mvdm_vm_input.c"
#undef mvdm_vm_input_keys
#define mvdm_vm_io_dispatch original_vm_io_dispatch
#include "compat/mvdm_vm_io.c"
#undef mvdm_vm_io_dispatch
extern void test_vm_io_result(const console_io_request *, DWORD, DWORD);
extern void test_vm_io_records(uint32_t, uint32_t, const void *, uint32_t);
DWORD mvdm_vm_io_dispatch(mvdm_vm_io *context, const HANDLE cancel[4],
    const console_io_request *request, console_io_reply *reply)
{
    DWORD error = original_vm_io_dispatch(context, cancel, request, reply);
    DWORD saved = GetLastError();
    test_vm_io_result(request, error,
        !error && reply ? reply->error : 0);
    if (!error && reply && !reply->error && request) {
        if (request->operation == CONSOLE_IO_READ_INPUT)
            test_vm_io_records((uint32_t)(uintptr_t)mvdm_vm_io_input(context), request->operation,
                reply->data, reply->state.count);
        else if (request->operation == CONSOLE_IO_PREPEND_KEYS)
            test_vm_io_records((uint32_t)(uintptr_t)mvdm_vm_io_input(context), request->operation,
                request->data, request->state.count);
    }
    SetLastError(saved);
    return error;
}

DWORD mvdm_vm_input_keys(mvdm_vm_input *io, const KEY_EVENT_RECORD *keys, uint32_t count)
{
    DWORD error = original_vm_io_keys(io, keys, count), saved = GetLastError();
    uint32_t i;
    if (!error) for (i = 0; i < count; ++i) {
        console_io_input input = {0};
        input.type = KEY_EVENT;
        input.event.key.key_down = keys[i].bKeyDown;
        input.event.key.character = keys[i].uChar.UnicodeChar;
        test_vm_io_records((uint32_t)(uintptr_t)io, 0x100, &input, 1);
    }
    SetLastError(saved);
    return error;
}
