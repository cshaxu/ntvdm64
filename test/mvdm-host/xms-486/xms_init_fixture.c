#include "memapi.h"
#include "suballoc.h"
#include "umb.h"
#include "xms.h"

#include <stdlib.h>
#include <stdio.h>

#define MVDM_HOST_XMS_486_TEST_XMS_BASE_ADDRESS (1024u * 1024u + 64u * 1024u)
#define MVDM_HOST_XMS_486_TEST_XMS_SIZE_KB 2048u
#define MVDM_HOST_XMS_486_TEST_XMS_RESERVATION_BYTES ((MVDM_HOST_XMS_486_TEST_XMS_SIZE_KB - 64u) * 1024u)

extern PVOID ExtMemSA;
extern ULONG xmsMemorySize;
extern BOOL XMSInit(int argc, char *argv[]);

static NTSTATUS mvdm_host_xms_486_test_allocation_status;
static ULONG mvdm_host_xms_486_test_allocation_address;
static ULONG mvdm_host_xms_486_test_allocation_calls;
static ULONG mvdm_host_xms_486_test_commit_calls;
static ULONG mvdm_host_xms_486_test_decommit_calls;
static ULONG mvdm_host_xms_486_test_sas_commits;
static ULONG mvdm_host_xms_486_test_sas_decommits;
BOOL sas_manage_xms(PVOID address, ULONG size, int action)
{
    if ((ULONG_PTR)address != MVDM_HOST_XMS_486_TEST_XMS_BASE_ADDRESS || size != 4096u)
        return FALSE;
    if (action == 1) ++mvdm_host_xms_486_test_sas_commits;
    else if (action == 2) ++mvdm_host_xms_486_test_sas_decommits;
    else return FALSE;
    return TRUE;
}

/* Startup registers this original callback but must not execute a move. */
unsigned char *Sim32pGetVDMPointer(ULONG address, unsigned char protected_mode)
{
    (void)address;
    (void)protected_mode;
    abort();
}
void sas_overwrite_memory(void *address, ULONG size)
{
    (void)address;
    (void)size;
    abort();
}


/* The original XMS startup only asks this path to commit any currently-free
 * UMB.  This focused source test has no UMB inventory, so preserve the
 * original successful-empty result without introducing a UMB provider. */
BOOL ReserveUMB(WORD owner, PVOID *address, DWORD *size)
{
    if (owner != UMB_OWNER_RAM) abort();
    *address = NULL;
    *size = 0u;
    return TRUE;
}

NTSTATUS VdmAllocateVirtualMemory(PULONG address, ULONG size, BOOLEAN commit)
{
    if (size != MVDM_HOST_XMS_486_TEST_XMS_RESERVATION_BYTES || commit) abort();
    mvdm_host_xms_486_test_allocation_calls += 1u;
    if (mvdm_host_xms_486_test_allocation_status == 0) *address = mvdm_host_xms_486_test_allocation_address;
    return mvdm_host_xms_486_test_allocation_status;
}

NTSTATUS VdmCommitVirtualMemory(ULONG address, ULONG size)
{
    mvdm_host_xms_486_test_commit_calls += 1u;
    return xmsCommitBlock(address, size);
}

NTSTATUS VdmDeCommitVirtualMemory(ULONG address, ULONG size)
{
    mvdm_host_xms_486_test_decommit_calls += 1u;
    return xmsDecommitBlock(address, size);
}

static int mvdm_host_xms_486_test_fixture_run_branch(NTSTATUS selected_status, ULONG expect_vdm_callbacks)
{
    ULONG address;
    int passed;

    mvdm_host_xms_486_test_allocation_status = selected_status;
    mvdm_host_xms_486_test_allocation_address = MVDM_HOST_XMS_486_TEST_XMS_BASE_ADDRESS;
    mvdm_host_xms_486_test_allocation_calls = 0u;
    mvdm_host_xms_486_test_commit_calls = 0u;
    mvdm_host_xms_486_test_decommit_calls = 0u;
    mvdm_host_xms_486_test_sas_commits = 0u;
    mvdm_host_xms_486_test_sas_decommits = 0u;
    ExtMemSA = NULL;
    xmsMemorySize = MVDM_HOST_XMS_486_TEST_XMS_SIZE_KB;

    if (!XMSInit(0, NULL) || ExtMemSA == NULL || mvdm_host_xms_486_test_allocation_calls != 1u)
        return 0;
    passed = mvdm_host_xms_486_test_sas_commits == 0 && mvdm_host_xms_486_test_sas_decommits == 0 &&
        SAAllocate(ExtMemSA, 1024u, &address) && address == MVDM_HOST_XMS_486_TEST_XMS_BASE_ADDRESS &&
        mvdm_host_xms_486_test_commit_calls == expect_vdm_callbacks && mvdm_host_xms_486_test_sas_commits == 1 &&
        SAFree(ExtMemSA, 1024u, address) &&
        mvdm_host_xms_486_test_decommit_calls == expect_vdm_callbacks && mvdm_host_xms_486_test_sas_decommits == 1;
    free(ExtMemSA);
    ExtMemSA = NULL;
    return passed;
}

int main(void)
{
    if (!mvdm_host_xms_486_test_fixture_run_branch(0, 1)) return 2;
    if (!mvdm_host_xms_486_test_fixture_run_branch((NTSTATUS)0xc0000002L, 0)) return 3;
    puts("XMS_STARTUP_CALLBACKS_PASS reserved=1 fallback=1");
    return 0;
}
