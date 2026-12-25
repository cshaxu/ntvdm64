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

int WINAPI compat_redirector_test_fixture_oem_conversion(UINT cp, DWORD flags, LPCWCH text, int chars,
    LPSTR bytes, int capacity, LPCCH replacement, LPBOOL replaced)
{
    return WideCharToMultiByte(cp == CP_OEMCP ? 932 : cp, flags, text, chars,
        bytes, capacity, replacement, replaced);
}

static uint8_t compat_redirector_test_memory[8192], compat_redirector_test_buffer[4096];
static guest_memory_lease compat_redirector_test_active;
static unsigned compat_redirector_test_acquisitions, compat_redirector_test_releases;
static int compat_redirector_test_available;
static unsigned compat_redirector_test_reject_release;
/* Controlled real-mode address provider; this fixture tests copy and lease
 * lifetime, not the production CCPU selector resolver. */
int __cdecl mvdm_softpc_effective_address(uint16_t segment, uint32_t offset,
    uint32_t *address_out)
{
    if (address_out == NULL) return 0;
    *address_out = ((uint32_t)segment << 4) + offset;
    return 1;
}
static compat_host_context compat_redirector_test_context;
compat_host_context *compat_host_context_current(void){return &compat_redirector_test_context;}
int __cdecl ccpu_guest_memory_acquire(const compat_host_context *owner,uint32_t address, uint32_t count,
    uint32_t access, guest_memory_lease **lease, uint8_t **bytes)
{
    if (owner!=&compat_redirector_test_context || !compat_redirector_test_available || compat_redirector_test_active.epoch || count > sizeof(compat_redirector_test_buffer) ||
            address > sizeof(compat_redirector_test_memory) || count > sizeof(compat_redirector_test_memory) - address)
        return 0;
    compat_redirector_test_active.epoch = 1;
    compat_redirector_test_active.address = address;
    compat_redirector_test_active.byte_count = count;
    compat_redirector_test_active.access = access;
    memcpy(compat_redirector_test_buffer, compat_redirector_test_memory + address, count);
    *lease = &compat_redirector_test_active;
    *bytes = compat_redirector_test_buffer;
    ++compat_redirector_test_acquisitions;
    return 1;
}
int __cdecl ccpu_guest_memory_release(const compat_host_context *owner,guest_memory_lease *lease, int commit)
{
    if (owner!=&compat_redirector_test_context || lease != &compat_redirector_test_active || !compat_redirector_test_active.epoch) return 0;
    compat_redirector_test_active.epoch = 0;
    if (++compat_redirector_test_releases == compat_redirector_test_reject_release) return 0;
    if (commit) {
        if (compat_redirector_test_active.access != GUEST_MEMORY_ACCESS_WRITE) return 0;
        memcpy(compat_redirector_test_memory + compat_redirector_test_active.address, compat_redirector_test_buffer, compat_redirector_test_active.byte_count);
    }
    return 1;
}

#define COMPAT_REDIRECTOR_TEST_CHECK(expr) do { if (!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main(void)
{
    static const uint8_t fields[] = {0, 0, 0, 0, 0x34, 0x12, 0x78, 0x56};
    char payload[4097];
    char encoded[8];
    uint32_t target;
    unsigned before;

    COMPAT_REDIRECTOR_TEST_CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 0, "x", 2));
    compat_redirector_test_available = 1;
    before = compat_redirector_test_acquisitions;
    COMPAT_REDIRECTOR_TEST_CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 1, NULL, 2));
    COMPAT_REDIRECTOR_TEST_CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 1, "x", 0));
    COMPAT_REDIRECTOR_TEST_CHECK(compat_redirector_test_acquisitions == before);
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_ansi_to_guest(1, 1, "ok", 3) && !memcmp(compat_redirector_test_memory + 17, "ok", 3));
    COMPAT_REDIRECTOR_TEST_CHECK(!mvdm_redirector_copy_ansi_to_guest(0, sizeof(compat_redirector_test_memory) - 1, "x", 2));
    before = compat_redirector_test_acquisitions;
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_wide_to_guest(0, 32, L"user", 4) == NERR_BufTooSmall);
    COMPAT_REDIRECTOR_TEST_CHECK(compat_redirector_test_acquisitions == before);
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_wide_to_guest(0, 32, L"user", 5) == NERR_Success);
    COMPAT_REDIRECTOR_TEST_CHECK(!memcmp(compat_redirector_test_memory + 32, "user", 5));
    COMPAT_REDIRECTOR_TEST_CHECK(WideCharToMultiByte(932, 0, L"\x65e5", -1, encoded, sizeof(encoded), NULL, NULL) == 3);
    before = compat_redirector_test_acquisitions;
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_wide_to_guest(0, 48, L"\x65e5", 2) == NERR_BufTooSmall);
    COMPAT_REDIRECTOR_TEST_CHECK(compat_redirector_test_acquisitions == before && compat_redirector_test_memory[48] == 0);
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_wide_to_guest(0, 48, L"\x65e5", 3) == NERR_Success);
    COMPAT_REDIRECTOR_TEST_CHECK(!memcmp(compat_redirector_test_memory + 48, encoded, 3) && compat_redirector_test_memory[51] == 0);
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_wide_to_guest(0, 56, L"", 0) == NERR_BufTooSmall);
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_wide_to_guest(0, 56, L"", 1) == NERR_Success);
    COMPAT_REDIRECTOR_TEST_CHECK(compat_redirector_test_memory[56] == 0);
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_wide_to_guest(0, 56, NULL, 1) == ERROR_INVALID_ADDRESS);
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_wide_to_guest(0, 56, L"user", UINT32_MAX) == NERR_Success);
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_wide_to_guest(0, sizeof(compat_redirector_test_memory) - 1, L"user", 5) == ERROR_INVALID_ADDRESS);
    memcpy(compat_redirector_test_memory + 64, fields, sizeof(fields));
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_cd_name_target(0, 64, 1, &target) && target == 0x56781234);
    COMPAT_REDIRECTOR_TEST_CHECK(!memcmp(compat_redirector_test_memory + 64, fields, sizeof(fields)));

    memcpy(compat_redirector_test_memory + 73, fields, sizeof(fields));
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_cd_name_target(0, 73, 1, &target) && target == 0x56781234);
    COMPAT_REDIRECTOR_TEST_CHECK(!mvdm_redirector_cd_name_target(0, 73, 3, &target) && target == 0x56781234);
    memset(payload, 'a', sizeof(payload));
    before = compat_redirector_test_releases;
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_ansi_to_guest(0, 128, payload, sizeof(payload)));
    COMPAT_REDIRECTOR_TEST_CHECK(compat_redirector_test_releases == before + 2 && !memcmp(compat_redirector_test_memory + 128, payload, sizeof(payload)));
    memset(compat_redirector_test_memory + 128, 0, sizeof(payload));
    compat_redirector_test_reject_release = compat_redirector_test_releases + 2;
    before = compat_redirector_test_acquisitions;
    COMPAT_REDIRECTOR_TEST_CHECK(!mvdm_redirector_copy_ansi_to_guest(0, 128, payload, sizeof(payload)));
    COMPAT_REDIRECTOR_TEST_CHECK(compat_redirector_test_acquisitions == before + 2 && compat_redirector_test_releases == compat_redirector_test_acquisitions && !compat_redirector_test_active.epoch);
    COMPAT_REDIRECTOR_TEST_CHECK(!memcmp(compat_redirector_test_memory + 128, payload, 4096) && compat_redirector_test_memory[128 + 4096] == 0);
    compat_redirector_test_available = 0;
    COMPAT_REDIRECTOR_TEST_CHECK(mvdm_redirector_copy_wide_to_guest(0, 16, L"user", 5) == ERROR_INVALID_ADDRESS);
    COMPAT_REDIRECTOR_TEST_CHECK(!compat_redirector_test_active.epoch);
    puts("COMPAT_REDIRECTOR_GUEST_COPY_PASS");
    return 0;
}
