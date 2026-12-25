#include "xms.h"
#include "suballoc.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MVDM_HOST_XMS_486_TEST_MEMORY_SIZE 131072u
static unsigned char mvdm_host_xms_486_test_memory[MVDM_HOST_XMS_486_TEST_MEMORY_SIZE], mvdm_host_xms_486_test_expected[MVDM_HOST_XMS_486_TEST_MEMORY_SIZE];
static unsigned mvdm_host_xms_486_test_commits, mvdm_host_xms_486_test_decommits, mvdm_host_xms_486_test_notifications;
static uintptr_t mvdm_host_xms_486_test_notified_address;
static ULONG mvdm_host_xms_486_test_notified_size;

/* Original xmsMoveMemory's flat backing and overwrite notification endpoints. */
unsigned char *Sim32pGetVDMPointer(ULONG address, unsigned char protected_mode)
{
    if (address || protected_mode) abort();
    return mvdm_host_xms_486_test_memory;
}
void sas_overwrite_memory(void *address, ULONG size)
{
    if ((uintptr_t)address > MVDM_HOST_XMS_486_TEST_MEMORY_SIZE || size > MVDM_HOST_XMS_486_TEST_MEMORY_SIZE - (uintptr_t)address) abort();
    ++mvdm_host_xms_486_test_notifications;
    mvdm_host_xms_486_test_notified_address = (uintptr_t)address;
    mvdm_host_xms_486_test_notified_size = size;
}

/* Test endpoint for original CPU40 SAS management. Production uses stubs.c. */
BOOL sas_manage_xms(PVOID address, ULONG size, int action)
{
    if ((ULONG)address > MVDM_HOST_XMS_486_TEST_MEMORY_SIZE || size > MVDM_HOST_XMS_486_TEST_MEMORY_SIZE - (ULONG)address) return FALSE;
    if (action == 1) ++mvdm_host_xms_486_test_commits;
    else if (action == 2) ++mvdm_host_xms_486_test_decommits;
    else return FALSE;
    return TRUE;
}
#define MVDM_HOST_XMS_486_TEST_CHECK(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
int main(void)
{
    PVOID pool;
    ULONG a, available, largest;
    unsigned i;
    memset(mvdm_host_xms_486_test_memory, 0x5a, sizeof(mvdm_host_xms_486_test_memory));
    pool = SAInitialize(0, MVDM_HOST_XMS_486_TEST_MEMORY_SIZE, xmsCommitBlock, xmsDecommitBlock, xmsMoveMemory);
    MVDM_HOST_XMS_486_TEST_CHECK(pool && SAAllocate(pool, MVDM_HOST_XMS_486_TEST_MEMORY_SIZE, &a) && a == 0);
    MVDM_HOST_XMS_486_TEST_CHECK(SAFree(pool, 8192, 65536));
    MVDM_HOST_XMS_486_TEST_CHECK(SAQueryFree(pool, &available, &largest) && available == 8192 && largest == 8192);
    MVDM_HOST_XMS_486_TEST_CHECK(SAAllocate(pool, 8192, &a) && a == 65536);
    MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_notifications == 0 && mvdm_host_xms_486_test_memory[65536] == 0x5a && mvdm_host_xms_486_test_memory[69632] == 0x5a);
    MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_commits == MVDM_HOST_XMS_486_TEST_MEMORY_SIZE / 4096u + 8192u / 4096u &&
        mvdm_host_xms_486_test_decommits == 8192u / 4096u);
    MVDM_HOST_XMS_486_TEST_CHECK(SAFree(pool, MVDM_HOST_XMS_486_TEST_MEMORY_SIZE, 0));
    MVDM_HOST_XMS_486_TEST_CHECK(SAQueryFree(pool, &available, &largest) && available == MVDM_HOST_XMS_486_TEST_MEMORY_SIZE);
    free(pool);
    puts("XMS_MAPPED_CONTENTS_RETAINED");
    for (i=0; i<5000; ++i) mvdm_host_xms_486_test_memory[100+i]=(unsigned char)(i*17);
    memcpy(mvdm_host_xms_486_test_expected, mvdm_host_xms_486_test_memory, sizeof(mvdm_host_xms_486_test_memory)); memmove(mvdm_host_xms_486_test_expected+200, mvdm_host_xms_486_test_expected+100, 5000);
    xmsMoveMemory(200, 100, 5000);
    MVDM_HOST_XMS_486_TEST_CHECK(!memcmp(mvdm_host_xms_486_test_memory, mvdm_host_xms_486_test_expected, sizeof(mvdm_host_xms_486_test_memory)));
    MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_notifications == 1 && mvdm_host_xms_486_test_notified_address == 200 && mvdm_host_xms_486_test_notified_size == 5000);
    puts("XMS_MAPPED_OVERLAP_AND_NOTIFY_PASS");
    return 0;
}
