#include "compat/include/mvdm_command_guest_directory.h"
#include "compat/include/guest_memory_lease.h"
#include "compat/include/host_context.h"

#include <stdio.h>
#include <string.h>
#include "compat/include/command_services.h"
#include "mvdm-host/inc/doswow.h"
#include "mvdm-host/inc/curdir.h"
#include "command-directory-owner.inc"
const compat_command_services *compat_command_current_services(void)
{
    static const compat_command_services services = { .directory_instance = dem_command_directory_instance };
    return &services;
}

typedef struct {
    guest_memory_lease_context lease;
    uint8_t bytes[0x1000];
} fixture_memory;
static fixture_memory first_memory, second_memory;
static uint32_t fail_address = 0xffffffffu;

int ccpu_guest_memory_copy(guest_memory_lease_context *context, uint32_t epoch,
    uint32_t address, uint8_t *bytes, uint32_t byte_count, int write)
{
    const fixture_memory *memory = context == &first_memory.lease ? &first_memory :
        context == &second_memory.lease ? &second_memory : NULL;
    if (!memory || write || !bytes || !context->active || context->epoch != epoch ||
        (fail_address >= address && fail_address - address < byte_count) ||
        address > sizeof(memory->bytes) ||
        byte_count > sizeof(memory->bytes) - address) return 0;
    memcpy(bytes, memory->bytes + address, byte_count);
    return 1;
}

int main(void)
{
    compat_host_context first = { .state = COMPAT_HOST_CONTEXT_ACTIVE,
        .epoch = 1, .guest_memory = &first_memory.lease };
    compat_host_context second = { .state = COMPAT_HOST_CONTEXT_ACTIVE,
        .epoch = 1, .guest_memory = &second_memory.lease };
    uint32_t directory, directory_bytes;

    if (!guest_memory_lease_begin(first.guest_memory) ||
        !guest_memory_lease_begin(second.guest_memory) ||
        !compat_host_context_bind(&first)) return 1;
    /* DOS owns the directory pointer; resolve its current far value. */
    first_memory.bytes[0x308u] = 0x00;
    first_memory.bytes[0x309u] = 0x04;
    if (!mvdm_command_guest_state_register_doswow(0u, 0x300u) ||
        !mvdm_command_guest_state_directory_instance(&directory, &directory_bytes) ||
        directory != 0x400u || directory_bytes != 71u) return 1;

    if (mvdm_command_guest_state_directory_instance(NULL, &directory_bytes) ||
        mvdm_command_guest_state_directory_instance(&directory, NULL)) return 12;
    /* Reject a fault anywhere in the live pointer or target, not unrelated fields. */
    const uint32_t pointer = 0x300u + offsetof(DOSWOWDATA, lpCDSBuffer);
    const uint32_t faults[] = {pointer, pointer+3u, 0x400u, 0x400u+sizeof(CDS)-1u};
    for (unsigned i=0; i<sizeof(faults)/sizeof(faults[0]); ++i) {
        fail_address = faults[i];
        directory = directory_bytes = 99;
        if (mvdm_command_guest_state_directory_instance(&directory, &directory_bytes) ||
            directory || directory_bytes) return 13;
    }
    fail_address = pointer-1u;
    if (!mvdm_command_guest_state_directory_instance(&directory, &directory_bytes) ||
        directory != 0x400u || directory_bytes != sizeof(CDS)) return 14;
    fail_address = 0xffffffffu;
    if (!mvdm_command_guest_state_register_doswow(0x10u, 0x200u) ||
        !mvdm_command_guest_state_directory_instance(&directory, &directory_bytes) ||
        directory != 0x400u || directory_bytes != 71u) return 15;
    if (!mvdm_command_guest_state_register_doswow(0u, 0x300u)) return 16;
    /* DOS may patch the segment later; resolve the live far pointer. */
    first_memory.bytes[0x308u] = 0x20;
    first_memory.bytes[0x309u] = 0x03;
    first_memory.bytes[0x30au] = 0x10;
    if (!mvdm_command_guest_state_directory_instance(&directory, &directory_bytes) ||
        directory != 0x420u) return 10;
    if (!compat_host_context_unbind(&first) || !compat_host_context_bind(&second) ||
        mvdm_command_guest_state_directory_instance(&directory, &directory_bytes))
        return 3;
    if (!compat_host_context_unbind(&second) || !compat_host_context_bind(&first)) return 4;
    guest_memory_lease_end(first.guest_memory);
    if (mvdm_command_guest_state_directory_instance(&directory, &directory_bytes))
        return 5;
    if (!guest_memory_lease_begin(first.guest_memory) ||
        mvdm_command_guest_state_directory_instance(&directory, &directory_bytes) ||
        !mvdm_command_guest_state_register_doswow(0u, 0x300u) ||
        !mvdm_command_guest_state_directory_instance(&directory, &directory_bytes) ||
        directory != 0x420u) return 6;
    mvdm_command_guest_state_clear_doswow();
    if (mvdm_command_guest_state_directory_instance(&directory, &directory_bytes))
        return 11;

    if (!compat_host_context_unbind(&first)) return 7;
    guest_memory_lease_end(first.guest_memory);
    guest_memory_lease_end(second.guest_memory);
    compat_host_context_dispose(&first);
    compat_host_context_dispose(&second);
    puts("DEM_COMMAND_DIRECTORY_PASS live_far_pointer=1 invalid_reads=4 owner_isolation=1 epoch_retry=1");
    return 0;
}
