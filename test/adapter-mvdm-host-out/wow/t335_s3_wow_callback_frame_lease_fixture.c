#include "../../common/guest_memory_fixture.h"
#include "wow_callback_frame_lease.h"

#include <stdio.h>
#include <string.h>

#include "compat/include/opennt_support_types.h"
#include "ntvdm-exe/session/session.h"

typedef struct fixture_memory {
    uint8_t bytes[128];
    uint32_t reads;
    uint32_t writes;
} fixture_memory;

/* Resource leases must not enter the independent CPU control-restore path. */
#include <stdlib.h>
unsigned short getCS(void) { abort(); }
unsigned short getIP(void) { abort(); }
int32_t c_getPE(void) { abort(); }
int32_t c_getVM(void) { abort(); }
int32_t c_getCPL(void) { abort(); }
void c_setPE(int32_t v) { (void)v; abort(); }
void c_setVM(int32_t v) { (void)v; abort(); }
void c_setCPL(int32_t v) { (void)v; abort(); }
int32_t c_setCS(uint16_t v) { (void)v; abort(); }
int32_t c_setSS(uint16_t v) { (void)v; abort(); }
void setSP(uint16_t v) { (void)v; abort(); }
void setIP(uint16_t v) { (void)v; abort(); }
BOOL WINAPI wow_user_worker_active(void) { abort(); }
void WINAPI wow_user_native_call_failed(const char *where, DWORD error)
{ (void)where; (void)error; abort(); }

int mvdm_softpc_protected_address(uint16_t selector, uint32_t offset,
    uint32_t *address_out)
{
    if (address_out == NULL) return 0;
    if (selector == 0x5678u) *address_out = UINT32_MAX - 15u;
    else if (selector == 0x1234u) *address_out = offset;
    else return 0;
    return 1;
}

static int read_memory(void *context, uint32_t address, uint8_t *bytes,
    uint32_t byte_count)
{
    fixture_memory *memory = (fixture_memory *)context;
    if (memory == NULL || address > sizeof(memory->bytes) ||
        byte_count > sizeof(memory->bytes) - address) return 0;
    memcpy(bytes, memory->bytes + address, byte_count);
    memory->reads++;
    return 1;
}

static int write_memory(void *context, uint32_t address, const uint8_t *bytes,
    uint32_t byte_count)
{
    fixture_memory *memory = (fixture_memory *)context;
    if (memory == NULL || address > sizeof(memory->bytes) ||
        byte_count > sizeof(memory->bytes) - address) return 0;
    memcpy(memory->bytes + address, bytes, byte_count);
    memory->writes++;
    return 1;
}

static int protected_rejection_cases(fixture_memory *memory)
{
    static const struct { uint32_t vp, bytes, access; } rejected[] = {
        {0x43210020u, 8u, GUEST_MEMORY_ACCESS_READ},
        {0x56780000u, 32u, GUEST_MEMORY_ACCESS_READ},
        {0x1234007cu, 8u, GUEST_MEMORY_ACCESS_READ},
        {0x12340000u, 0u, GUEST_MEMORY_ACCESS_READ},
        {0x12340000u, 8u, 0u}
    };
    wow_callback_frame_lease view;
    uint32_t reads = memory->reads, writes = memory->writes;
    unsigned i;
    for (i = 0; i < sizeof(rejected) / sizeof(rejected[0]); ++i) {
        memset(&view, 0xcc, sizeof(view));
        if (wow_callback_frame_acquire_protected_vp(rejected[i].vp, rejected[i].bytes,
                rejected[i].access, &view) || view.lease || view.bytes ||
                view.guest_address || view.byte_count || view.access) return 0;
    }
    if (memory->reads != reads || memory->writes != writes ||
        !wow_callback_frame_acquire_protected_vp(0x12340008u, 4u,
            GUEST_MEMORY_ACCESS_READ, &view)) return 0;
    return view.bytes[0] == 0x42u && view.guest_address == 8u && view.byte_count == 4u &&
        wow_callback_frame_release(&view, 0) && memory->writes == writes;
}

int main(void)
{
    session owner;
    fixture_memory memory;
    wow_callback_frame_lease source_frame;
    wow_callback_frame_lease callback_frame;
    POPENNT_SUPPORT_TEB teb;

    memset(&memory, 0, sizeof(memory));
    teb = opennt_support_current_teb();
    if (teb == NULL || teb->WOW32Reserved != NULL) return 7;
    teb->WOW32Reserved = &owner;
    if (opennt_support_current_teb()->WOW32Reserved != &owner) return 8;
    teb->WOW32Reserved = NULL;
    memory.bytes[8] = 0x42u;
    session_initialize(&owner, 335u);
    if (!session_activate(&owner) ||
        !fixture_session_memory_begin(&owner, &memory, read_memory, write_memory) ||
        !session_thread_bind(&owner) ||
        !wow_callback_frame_acquire_protected_vp(0x12340008u, 4u,
        GUEST_MEMORY_ACCESS_READ, &source_frame) ||
        source_frame.bytes[0] != 0x42u ||
        !wow_callback_frame_acquire_linear(16u, 4u,
        GUEST_MEMORY_ACCESS_WRITE, &callback_frame)) return 1;
    /* Remaining resource consumers may hold separate read/write leases.
     * This is no longer a CallBack16 mapping test: that body uses the
     * original protected-mode resolver and native descriptor mapping. */
    callback_frame.bytes[0] = 0x99u;
    if (!wow_callback_frame_release(&callback_frame, 1) ||
        !wow_callback_frame_release(&source_frame, 0) ||
        memory.bytes[16] != 0x99u || memory.writes != 1u) return 2;
    if (wow_callback_frame_release(&source_frame, 0)) return 3;
    if (!wow_callback_frame_acquire_linear(20u, 4u,
        GUEST_MEMORY_ACCESS_WRITE, &callback_frame))
        return 2;
    callback_frame.bytes[0] = 0x11u;
    if (!wow_callback_frame_release(&callback_frame, 0) ||
        memory.bytes[20] != 0u || memory.writes != 1u) return 4;
    if (!protected_rejection_cases(&memory)) return 9;
    if (!session_thread_unbind(&owner)) return 5;
    session_guest_memory_end(&owner);
    if (!session_dispose(&owner)) return 6;
    puts("WOW_PROTECTED_RESOURCE_LEASE rejected=5 retry=1 writes=0");
    return 0;
}
