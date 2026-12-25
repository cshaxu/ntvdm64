#include "../../support/session_guest_memory_fixture.h"
#include "ntvdm-exe/session/session.h"

#include <string.h>

typedef struct ntvdm_exe_test_memory {
    uint8_t bytes[64];
    uint32_t read_count;
    uint32_t write_count;
} ntvdm_exe_test_memory;

static int ntvdm_exe_test_read_memory(void *context, uint32_t address, uint8_t *bytes,
    uint32_t byte_count)
{
    ntvdm_exe_test_memory *memory = (ntvdm_exe_test_memory *)context;
    if (address > sizeof(memory->bytes) || byte_count > sizeof(memory->bytes) - address)
        return 0;
    memcpy(bytes, memory->bytes + address, byte_count);
    ++memory->read_count;
    return 1;
}

static int ntvdm_exe_test_write_memory(void *context, uint32_t address, const uint8_t *bytes,
    uint32_t byte_count)
{
    ntvdm_exe_test_memory *memory = (ntvdm_exe_test_memory *)context;
    if (address > sizeof(memory->bytes) || byte_count > sizeof(memory->bytes) - address)
        return 0;
    memcpy(memory->bytes + address, bytes, byte_count);
    ++memory->write_count;
    return 1;
}

int main(void)
{
    ntvdm_exe_session instance;
    ntvdm_exe_test_memory memory;
    guest_memory_lease *lease;
    uint8_t *bytes;

    memset(&memory, 0, sizeof(memory));
    memory.bytes[8] = 0x11u;
    ntvdm_exe_session_initialize(&instance, 1u);
    if (ntvdm_exe_session_activate(&instance) == 0 ||
        fixture_session_memory_begin(&instance, &memory, ntvdm_exe_test_read_memory, ntvdm_exe_test_write_memory) == 0 ||
        mvdm_softpc_guest_memory_acquire(8u, 2u, GUEST_MEMORY_ACCESS_WRITE, &lease, &bytes) ||
        !ntvdm_exe_session_thread_bind(&instance) ||
        mvdm_softpc_guest_memory_acquire(8u, 2u,
            GUEST_MEMORY_ACCESS_WRITE, &lease, &bytes) == 0 || bytes[0] != 0x11u)
        return 1;
    bytes[1] = 0x22u;
    if (mvdm_softpc_guest_memory_release(lease, 1) == 0 ||
        memory.bytes[9] != 0x22u || memory.read_count != 1u || memory.write_count != 1u)
        return 2;
    instance.host_context.state = NTVDM_EXE_SESSION_STATE_COMPLETED;
    if (mvdm_softpc_guest_memory_acquire(8u, 1u,
            GUEST_MEMORY_ACCESS_READ, &lease, &bytes) != 0)
        return 3;
    instance.host_context.state = NTVDM_EXE_SESSION_STATE_ACTIVE;
    if (mvdm_softpc_guest_memory_acquire(8u, 1u,
            GUEST_MEMORY_ACCESS_READ, &lease, &bytes) == 0)
        return 4;
    ntvdm_exe_session_guest_memory_end(&instance);
    if (mvdm_softpc_guest_memory_release(lease, 0) != 0 ||
        !session_thread_unbind(&instance) ||
        ntvdm_exe_session_dispose_with_reason(&instance,NULL,NULL) == 0)
        return 5;
    return 0;
}
