#include <windows.h>
#include <lmerr.h>
#include <stdio.h>
#include <string.h>
#include "compat/include/guest_memory_access.h"
#include "compat/include/guest_memory_address.h"
#include "compat/include/guest_memory_lease.h"
#include "compat/include/mvdm_redirector_guest_copy.h"

static uint8_t memory[8192], buffer[4096];
static guest_memory_lease active;
static unsigned acquisitions, releases;
static int available;
static unsigned reject_release;
/* Controlled real-mode address provider; this fixture tests copy and lease
 * lifetime, not the production CCPU selector resolver. */
int __cdecl mvdm_softpc_effective_address(uint16_t segment, uint32_t offset,
    uint32_t *address_out)
{
    if (address_out == NULL) return 0;
    *address_out = ((uint32_t)segment << 4) + offset;
    return 1;
}
int __cdecl mvdm_softpc_guest_memory_acquire(uint32_t address, uint32_t count,
    uint32_t access, guest_memory_lease **lease, uint8_t **bytes)
{
    if (!available || active.active || count > sizeof(buffer) ||
            address > sizeof(memory) || count > sizeof(memory) - address)
        return 0;
    active.active = 1;
    active.address = address;
    active.byte_count = count;
    active.access = access;
    memcpy(buffer, memory + address, count);
    *lease = &active;
    *bytes = buffer;
    ++acquisitions;
    return 1;
}
int __cdecl mvdm_softpc_guest_memory_release(guest_memory_lease *lease, int commit)
{
    if (lease != &active || !active.active) return 0;
    active.active = 0;
    if (++releases == reject_release) return 0;
    if (commit) {
        if (active.access != GUEST_MEMORY_ACCESS_WRITE) return 0;
        memcpy(memory + active.address, buffer, active.byte_count);
    }
    return 1;
}

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main(void)
{
    static const uint8_t fields[] = {0, 0, 0, 0, 0x34, 0x12, 0x78, 0x56};
    char payload[4097];
    uint32_t target;
    unsigned before;

    CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 0, "x", 2));
    available = 1;
    CHECK(mvdm_redirector_copy_ansi_to_guest(1, 1, "ok", 3) && !memcmp(memory + 17, "ok", 3));
    CHECK(!mvdm_redirector_copy_ansi_to_guest(0, sizeof(memory) - 1, "x", 2));
    before = acquisitions;
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 32, L"user", 4) == NERR_BufTooSmall);
    CHECK(acquisitions == before);
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 32, L"user", 5) == NERR_Success);
    CHECK(!memcmp(memory + 32, "user", 5));
    memcpy(memory + 64, fields, sizeof(fields));
    CHECK(mvdm_redirector_cd_name_target(0, 64, 1, &target) && target == 0x56781234);
    CHECK(!memcmp(memory + 64, fields, sizeof(fields)));

    memset(payload, 'a', sizeof(payload));
    reject_release = releases + 2;
    before = acquisitions;
    CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 128, payload, sizeof(payload)));
    CHECK(acquisitions == before + 2 && releases == acquisitions && !active.active);
    CHECK(!memcmp(memory + 128, payload, 4096) && memory[128 + 4096] == 0);
    available = 0;
    CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 16, "x", 2) && !active.active);
    puts("COMPAT_REDIRECTOR_GUEST_COPY_PASS");
    return 0;
}
