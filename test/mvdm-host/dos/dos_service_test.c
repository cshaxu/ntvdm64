/* Run the DOS service projections with nonadjacent RAM pages. Only the
 * page table, CPU state and surrounding service calls are fixture-owned. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compat/include/guest_memory_access.h"
#include "compat/include/guest_location.h"
#include "compat/include/guest_memory_lease.h"
#include "compat/include/host_context.h"

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); return 1; \
} } while (0)

enum { PAGE = 4096, FIRST = PAGE, NEXT = 3 * PAGE };
static BYTE physical_ram[5 * PAGE];
static unsigned second;
static BOOL deny_write;
typedef uint32_t PHY_ADDR;
typedef BYTE IU8;

static int xtrn2phy(uint32_t linear, uint8_t access, PHY_ADDR *physical)
{
    if (linear < 0xe000 || linear >= 0x10000) return 0;
    if (linear >= 0xf000 && deny_write && (access & 1)) return 0;
    *physical = (linear < 0xf000 ? FIRST : second) + (linear & (PAGE - 1));
    return 1;
}

static int c_getCPL(void) { return 3; }
static int c_getVM(void) { return 1; }
static int c_getPG(void) { return 1; }
#define c_sas_memory_size() ((uint32_t)sizeof physical_ram)
#define SasWrapMask UINT32_MAX
#define SAS_RAM 1
static int c_sas_memory_type(PHY_ADDR p) { return p < sizeof physical_ram ? SAS_RAM : 0; }
static BYTE *c_GetPhyAdd(PHY_ADDR p) { return physical_ram + p; }
#define c_sas_stores(a,b,c) abort()
#define c_sas_loads(a,b,c) abort()
#include "memory.inc"

static PBYTE Sim32GetVDMPointer(ULONG address, int size, int protected_mode)
{
    PHY_ADDR physical;
    if (size || protected_mode) abort();
    return xtrn2phy((HIWORD(address) << 4) + LOWORD(address), 0, &physical)
        ? physical_ram + physical : NULL;
}

typedef struct { DWORD cchEnv, cchRemain; PCHAR lpszzEnv; } VDMENVBLK, *PVDMENVBLK;
static VDMENVBLK cmdVDMEnvBlk;
static BOOL DosEnvCreated;
static DWORD VdmExitCode;
static unsigned terminations;
static struct { WORD EnvSeg, EnvSize; } info;
#define pCMDInfo (&info)
#define FETCHWORD(x) (x)
#define STOREWORD(x,v) ((x) = (WORD)(v))
#define TerminateVDM() (++terminations)

static void deliver(void)
{
#include "deliver.inc"
}

static int transfer(unsigned count, unsigned next_page, BOOL reject)
{
    BYTE expected[sizeof physical_ram];
    unsigned head = min(count, 336u);
    info.EnvSeg = 0xeeb;
    info.EnvSize = 0x440;
    second = next_page;
    deny_write = reject;
    VdmExitCode = terminations = 0;
    DosEnvCreated = TRUE;
    memset(physical_ram, 0xa5, sizeof physical_ram);
    memcpy(expected, physical_ram, sizeof physical_ram);
    cmdVDMEnvBlk.cchEnv = count;
    char *src = cmdVDMEnvBlk.lpszzEnv = malloc(count);
    CHECK(src);
    memset(src, 'x', count);
    memcpy(src, "PATH=", 5);
    if (count == 1037) memcpy(src + 336 + 0x20c, "COMMAND", 7);
    src[count - 1] = src[count - 2] = 0;
    if (!reject) {
        memcpy(expected + FIRST + 0xeb0, src, head);
        memcpy(expected + second, src + head, count - head);
    }
    deliver();
    if (reject) {
        CHECK(terminations == 1 && VdmExitCode == ERROR_INVALID_ADDRESS);
        CHECK(info.EnvSize == 0x440 && DosEnvCreated);
        free(src);
    } else {
        CHECK(!terminations && !DosEnvCreated && info.EnvSize == count);
    }
    cmdVDMEnvBlk.lpszzEnv = NULL;
    for (unsigned i = 0; i < sizeof physical_ram; ++i) {
        if (physical_ram[i] != expected[i]) {
            fprintf(stderr, "environment size=%u page=%x physical=%x expected=%02x actual=%02x\n",
                count, second, i, expected[i], physical_ram[i]);
            return 1;
        }
    }
    return 0;
}

static int environment_pages(void)
{
    guest_memory_lease_context leases = {0};
    compat_host_context host = {0};
    host.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
    host.guest_memory = &leases;
    CHECK(compat_guest_memory_lease_begin(&leases) && COMPAT_WORKER_HOST_CONTEXT_BIND(&host));
    CHECK(!transfer(336, NEXT, FALSE));
    CHECK(!transfer(1037, FIRST + PAGE, FALSE));
    CHECK(!transfer(1037, NEXT, FALSE));
    CHECK(!transfer(337, NEXT, FALSE));
    CHECK(!transfer(1032, 0, FALSE));
    CHECK(!transfer(1037, NEXT, TRUE));
    compat_guest_memory_lease_end(&leases);
    compat_worker_host_context_dispose(&host);
    return 0;
}

/* The replay inputs are literal name/value pairs with no substitutions. */
static DWORD cmdExpandEnvironmentStrings(PVDMENVBLK block, PCHAR src, PCHAR dst, DWORD size)
{
    if (!block || strlen(src) >= size || strchr(src, '%')) abort();
    strcpy(dst, src);
    return (DWORD)strlen(src) + 1;
}

/* Force a real nonempty insertion failure after the replay controls. */
static BOOL reject_growth;
static void *resize_env(void *data, size_t size)
{
    return reject_growth ? NULL : realloc(data, size);
}

/* XP uses DWORD lengths and only consumes p1 on a successful name match. */
#define realloc resize_env
#pragma warning(push)
#pragma warning(disable:4267 4701 4703)
#include "setvar.inc"
#pragma warning(pop)
#undef realloc

static BOOL replay(PVDMENVBLK pVDMEnvBlk, PCHAR lpszzcmdEnv16)
{
    PCHAR lpszzEnv, p1, p2;
    DWORD Length;
    CHAR achBuffer[MAX_PATH + 1];
#include "replay.inc"
    return TRUE;
}

static int environment_replay(void)
{
    static const char base[] = "KEEP=1\0DROP=2\0";
    static const char result[] = "KEEP=1\0NEW=3\0";
    VDMENVBLK env = {sizeof base, 64, calloc(1, sizeof base + 64)};
    CHECK(env.lpszzEnv);
    memcpy(env.lpszzEnv, base, sizeof base);
    CHECK(replay(&env, "DROP\0\0DROP\0\0NEW\0" "3\0"));
    CHECK(env.cchEnv == sizeof result && !memcmp(env.lpszzEnv, result, sizeof result));
    CHECK(replay(&env, "DROP\0\0"));
    CHECK(env.cchEnv == sizeof result && !memcmp(env.lpszzEnv, result, sizeof result));
    env.cchRemain = 0;
    reject_growth = TRUE;
    CHECK(!replay(&env, "MORE\0value\0")); /* Original failure path frees the block. */
    return 0;
}

/* PSP +32h is a count followed by a 16:16 pointer. */
typedef struct { BYTE pad[0x32]; WORD PDB_JFN_Length; ULONG PDB_JFN_Pointer; } DOSPDB, *PDOSPDB;
typedef struct { WORD SFT_Ref_Count; HANDLE SFT_NTHandle; } DOSSFT, *PDOSSFT;
typedef struct { WORD SFCount; ULONG SFLink; DOSSFT SFTable[8]; } DOSSF, *PDOSSF;
static WORD current_psp, *pusCurrentPDB = &current_psp;
static DOSSF group, *pSFTHead = &group;
#define GetFreeSftEntry(head,index) (*(index) = 7, &(head)->SFTable[7])
#include "table.inc"
#pragma warning(push)
#pragma warning(disable:4131) /* Original K&R declaration. */
#include "allocate.inc"
#include "lookup.inc"
#include "release.inc"
#pragma warning(pop)

static int handle_pages(void)
{
    PDOSSFT sft = &group.SFTable[7], observed = NULL;
    PBYTE flat = NULL;
    group.SFCount = 8;
    group.SFLink = 0xffff;
    current_psp = 0xefe;
    second = NEXT;
    memset(physical_ram, 0, sizeof physical_ram);
    /* PSP crosses the page. Its physically adjacent page holds a decoy. */
    DOSPDB *decoy = (DOSPDB *)(physical_ram + FIRST + 0xfe0);
    decoy->PDB_JFN_Length = 20;
    decoy->PDB_JFN_Pointer = 0x0e100000;
    physical_ram[FIRST + 0x100 + 18] = 0xff;
    WORD length = 20;
    ULONG table = 0x0e200000;
    memcpy(physical_ram + NEXT + 0x12, &length, 2);
    memcpy(physical_ram + NEXT + 0x14, &table, 4);
    physical_ram[FIRST + 0x200 + 5] = 0xff;
    SHORT handle = VDDAllocateDosHandle(0, NULL, NULL);
    if (handle != 5) fprintf(stderr, "expected DOS handle 5, got %d\n", handle);
    CHECK(handle == 5 && physical_ram[FIRST + 0x205] == 7 && sft->SFT_Ref_Count == 1);
    sft->SFT_NTHandle = &group;
    CHECK(VDDRetrieveNtHandle(0, handle, &observed, &flat) == &group);
    CHECK(observed == sft && flat == physical_ram + FIRST + 0x200);
    CHECK(VDDReleaseDosHandle(0, handle) && !sft->SFT_Ref_Count && flat[5] == 0xff);
    CHECK(physical_ram[FIRST + 0x112] == 0xff);

    /* Now the table itself straddles two pages. A flat alias is impossible. */
    current_psp = 0xe00;
    DOSPDB *psp = (DOSPDB *)(physical_ram + FIRST);
    psp->PDB_JFN_Length = 20;
    psp->PDB_JFN_Pointer = 0x0eff0000;
    physical_ram[NEXT + 1] = physical_ram[FIRST + PAGE] = 0xff;
    flat = NULL;
    CHECK(VDDAllocateDosHandle(0, NULL, &flat) == -ERROR_INVALID_HANDLE && !flat);
    CHECK(VDDAllocateDosHandle(0x0e000000, NULL, NULL) == 17);
    CHECK(physical_ram[NEXT + 1] == 7 && physical_ram[FIRST + PAGE] == 0xff);
    CHECK(VDDAllocateDosHandle(0, NULL, NULL) == -ERROR_TOO_MANY_OPEN_FILES);
    sft->SFT_NTHandle = &group;
    CHECK(!VDDRetrieveNtHandle(0, 17, NULL, &flat) && !flat);
    CHECK(VDDRetrieveNtHandle(0, 17, NULL, NULL) == &group);
    CHECK(!VDDRetrieveNtHandle(0, 20, NULL, NULL));
    CHECK(VDDReleaseDosHandle(0, 17) && physical_ram[NEXT + 1] == 0xff);
    CHECK(!VDDReleaseDosHandle(0, 17) && !sft->SFT_Ref_Count);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "environment-pages")) return environment_pages();
    if (argc == 2 && !strcmp(argv[1], "environment-replay")) return environment_replay();
    if (argc == 2 && !strcmp(argv[1], "handle-pages")) return handle_pages();
    return 2;
}
