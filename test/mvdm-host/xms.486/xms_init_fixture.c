#include "memapi.h"
#include "suballoc.h"
#include "umb.h"
#include "xms.h"

#include <stdlib.h>
#include <stdio.h>

#define XMS_BASE_ADDRESS (1024u * 1024u + 64u * 1024u)
#define XMS_SIZE_KB 2048u
#define XMS_RESERVATION_BYTES ((XMS_SIZE_KB - 64u) * 1024u)

extern PVOID ExtMemSA;
extern ULONG xmsMemorySize;
extern BOOL XMSInit(int argc, char *argv[]);

static NTSTATUS allocation_status;
static ULONG allocation_address;
static ULONG allocation_calls;
static ULONG commit_calls;
static ULONG decommit_calls;
static ULONG sas_commits;
static ULONG sas_decommits;
BOOL sas_manage_xms(PVOID address, ULONG size, int action)
{
    if ((ULONG_PTR)address != XMS_BASE_ADDRESS || size != COMMIT_GRANULARITY)
        return FALSE;
    if (action == 1) ++sas_commits;
    else if (action == 2) ++sas_decommits;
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
    if (size != XMS_RESERVATION_BYTES || commit) abort();
    allocation_calls += 1u;
    if (allocation_status == 0) *address = allocation_address;
    return allocation_status;
}

NTSTATUS VdmCommitVirtualMemory(ULONG address, ULONG size)
{
    commit_calls += 1u;
    return xmsCommitBlock(address, size);
}

NTSTATUS VdmDeCommitVirtualMemory(ULONG address, ULONG size)
{
    decommit_calls += 1u;
    return xmsDecommitBlock(address, size);
}

static int fixture_run_branch(NTSTATUS selected_status, ULONG expect_vdm_callbacks)
{
    ULONG address;
    int passed;

    allocation_status = selected_status;
    allocation_address = XMS_BASE_ADDRESS;
    allocation_calls = 0u;
    commit_calls = 0u;
    decommit_calls = 0u;
    sas_commits = 0u;
    sas_decommits = 0u;
    ExtMemSA = NULL;
    xmsMemorySize = XMS_SIZE_KB;

    if (!XMSInit(0, NULL) || ExtMemSA == NULL || allocation_calls != 1u)
        return 0;
    passed = sas_commits == 0 && sas_decommits == 0 &&
        SAAllocate(ExtMemSA, 1024u, &address) && address == XMS_BASE_ADDRESS &&
        commit_calls == expect_vdm_callbacks && sas_commits == 1 &&
        SAFree(ExtMemSA, 1024u, address) &&
        decommit_calls == expect_vdm_callbacks && sas_decommits == 1;
    free(ExtMemSA);
    ExtMemSA = NULL;
    return passed;
}

int main(void)
{
    if (!fixture_run_branch(0, 1)) return 2;
    if (!fixture_run_branch((NTSTATUS)0xc0000002L, 0)) return 3;
    puts("XMS_STARTUP_CALLBACKS_PASS reserved=1 fallback=1");
    return 0;
}
