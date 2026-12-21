#include <windows.h>
#include <lmerr.h>
#include <stdio.h>
#include <string.h>
#include "compat/include/guest_memory_access.h"
#include "compat/include/guest_memory_lease.h"
#include "compat/include/mvdm_redirector_guest_copy.h"
#include "ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h"
#include "redirector-copy.inc"
#undef WideCharToMultiByte

int WINAPI fixture_oem_conversion(UINT cp, DWORD flags, LPCWCH text, int chars,
    LPSTR bytes, int capacity, LPCCH replacement, LPBOOL replaced)
{
    return WideCharToMultiByte(cp == CP_OEMCP ? 932 : cp, flags, text, chars,
        bytes, capacity, replacement, replaced);
}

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
static compat_host_context context;
compat_host_context *compat_host_context_current(void){return &context;}
int __cdecl ccpu_guest_memory_acquire(const compat_host_context *owner,uint32_t address, uint32_t count,
    uint32_t access, guest_memory_lease **lease, uint8_t **bytes)
{
    if (owner!=&context || !available || active.epoch || count > sizeof(buffer) ||
            address > sizeof(memory) || count > sizeof(memory) - address)
        return 0;
    active.epoch = 1;
    active.address = address;
    active.byte_count = count;
    active.access = access;
    memcpy(buffer, memory + address, count);
    *lease = &active;
    *bytes = buffer;
    ++acquisitions;
    return 1;
}
int __cdecl ccpu_guest_memory_release(const compat_host_context *owner,guest_memory_lease *lease, int commit)
{
    if (owner!=&context || lease != &active || !active.epoch) return 0;
    active.epoch = 0;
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
    char encoded[8];
    uint32_t target;
    unsigned before;

    CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 0, "x", 2));
    available = 1;
    before = acquisitions;
    CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 1, NULL, 2));
    CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 1, "x", 0));
    CHECK(acquisitions == before);
    CHECK(mvdm_redirector_copy_ansi_to_guest(1, 1, "ok", 3) && !memcmp(memory + 17, "ok", 3));
    CHECK(!mvdm_redirector_copy_ansi_to_guest(0, sizeof(memory) - 1, "x", 2));
    before = acquisitions;
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 32, L"user", 4) == NERR_BufTooSmall);
    CHECK(acquisitions == before);
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 32, L"user", 5) == NERR_Success);
    CHECK(!memcmp(memory + 32, "user", 5));
    CHECK(WideCharToMultiByte(932, 0, L"\x65e5", -1, encoded, sizeof(encoded), NULL, NULL) == 3);
    before = acquisitions;
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 48, L"\x65e5", 2) == NERR_BufTooSmall);
    CHECK(acquisitions == before && memory[48] == 0);
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 48, L"\x65e5", 3) == NERR_Success);
    CHECK(!memcmp(memory + 48, encoded, 3) && memory[51] == 0);
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 56, L"", 0) == NERR_BufTooSmall);
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 56, L"", 1) == NERR_Success);
    CHECK(memory[56] == 0);
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 56, NULL, 1) == ERROR_INVALID_ADDRESS);
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 56, L"user", UINT32_MAX) == NERR_Success);
    CHECK(mvdm_redirector_copy_wide_to_guest(0, sizeof(memory) - 1, L"user", 5) == ERROR_INVALID_ADDRESS);
    memcpy(memory + 64, fields, sizeof(fields));
    CHECK(mvdm_redirector_cd_name_target(0, 64, 1, &target) && target == 0x56781234);
    CHECK(!memcmp(memory + 64, fields, sizeof(fields)));

    memcpy(memory + 73, fields, sizeof(fields));
    CHECK(mvdm_redirector_cd_name_target(0, 73, 1, &target) && target == 0x56781234);
    CHECK(!mvdm_redirector_cd_name_target(0, 73, 3, &target) && target == 0x56781234);
    memset(payload, 'a', sizeof(payload));
    before = releases;
    CHECK(mvdm_redirector_copy_ansi_to_guest(0, 128, payload, sizeof(payload)));
    CHECK(releases == before + 2 && !memcmp(memory + 128, payload, sizeof(payload)));
    memset(memory + 128, 0, sizeof(payload));
    reject_release = releases + 2;
    before = acquisitions;
    CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 128, payload, sizeof(payload)));
    CHECK(acquisitions == before + 2 && releases == acquisitions && !active.epoch);
    CHECK(!memcmp(memory + 128, payload, 4096) && memory[128 + 4096] == 0);
    available = 0;
    CHECK(mvdm_redirector_copy_wide_to_guest(0, 16, L"user", 5) == ERROR_INVALID_ADDRESS);
    CHECK(!active.epoch);
    puts("COMPAT_REDIRECTOR_GUEST_COPY_PASS");
    return 0;
}
