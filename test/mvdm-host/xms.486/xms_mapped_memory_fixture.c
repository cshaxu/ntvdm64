#include "xms.h"
#include "suballoc.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MEMORY_SIZE 131072u
static unsigned char memory[MEMORY_SIZE], expected[MEMORY_SIZE];
static unsigned commits, decommits, notifications;
static uintptr_t notified_address;
static ULONG notified_size;

/* Original xmsMoveMemory's flat backing and overwrite notification endpoints. */
unsigned char *Sim32pGetVDMPointer(ULONG address, unsigned char protected_mode)
{
    if (address || protected_mode) abort();
    return memory;
}
void sas_overwrite_memory(void *address, ULONG size)
{
    if ((uintptr_t)address > MEMORY_SIZE || size > MEMORY_SIZE - (uintptr_t)address) abort();
    ++notifications;
    notified_address = (uintptr_t)address;
    notified_size = size;
}

/* Test endpoint for original CPU40 SAS management. Production uses stubs.c. */
BOOL sas_manage_xms(PVOID address, ULONG size, int action)
{
    if ((ULONG)address > MEMORY_SIZE || size > MEMORY_SIZE - (ULONG)address) return FALSE;
    if (action == 1) ++commits;
    else if (action == 2) ++decommits;
    else return FALSE;
    return TRUE;
}
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
int main(void)
{
    PVOID pool;
    ULONG a, available, largest;
    unsigned i;
    memset(memory, 0x5a, sizeof(memory));
    pool = SAInitialize(0, MEMORY_SIZE, xmsCommitBlock, xmsDecommitBlock, xmsMoveMemory);
    CHECK(pool && SAAllocate(pool, MEMORY_SIZE, &a) && a == 0);
    CHECK(SAFree(pool, 8192, 65536));
    CHECK(SAQueryFree(pool, &available, &largest) && available == 8192 && largest == 8192);
    CHECK(SAAllocate(pool, 8192, &a) && a == 65536);
    CHECK(notifications == 0 && memory[65536] == 0x5a && memory[69632] == 0x5a);
    CHECK(commits == MEMORY_SIZE / COMMIT_GRANULARITY + 8192u / COMMIT_GRANULARITY &&
        decommits == 8192u / COMMIT_GRANULARITY);
    CHECK(SAFree(pool, MEMORY_SIZE, 0));
    CHECK(SAQueryFree(pool, &available, &largest) && available == MEMORY_SIZE);
    free(pool);
    puts("XMS_MAPPED_CONTENTS_RETAINED");
    for (i=0; i<5000; ++i) memory[100+i]=(unsigned char)(i*17);
    memcpy(expected, memory, sizeof(memory)); memmove(expected+200, expected+100, 5000);
    xmsMoveMemory(200, 100, 5000);
    CHECK(!memcmp(memory, expected, sizeof(memory)));
    CHECK(notifications == 1 && notified_address == 200 && notified_size == 5000);
    puts("XMS_MAPPED_OVERLAP_AND_NOTIFY_PASS");
    return 0;
}
