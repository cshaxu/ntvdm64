#include <windows.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "suballoc.h"

static ULONG mvdm_host_suballoc_test_commit_calls;
static ULONG mvdm_host_suballoc_test_decommit_calls;
static ULONG mvdm_host_suballoc_test_move_calls;

#define MVDM_HOST_SUBALLOC_TEST_TEST_BASE 0x120000u
#define MVDM_HOST_SUBALLOC_TEST_TEST_SIZE 0x20000u
static unsigned char mvdm_host_suballoc_test_backing[MVDM_HOST_SUBALLOC_TEST_TEST_SIZE];
static ULONG mvdm_host_suballoc_test_fail_commit_call;
static ULONG mvdm_host_suballoc_test_fail_decommit_call;
static ULONG mvdm_host_suballoc_test_move_source, mvdm_host_suballoc_test_move_destination, mvdm_host_suballoc_test_move_size;

#define MVDM_HOST_SUBALLOC_TEST_CHECK(expression) do { if (!(expression)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expression); \
    return 1; } } while (0)

static NTSTATUS
mvdm_host_suballoc_test_fixture_commit(
    ULONG address,
    ULONG size
    )
{
    if (size != 4096u || address < 0x120000u) return (NTSTATUS)1;
    mvdm_host_suballoc_test_commit_calls += 1u;
    if (mvdm_host_suballoc_test_commit_calls == mvdm_host_suballoc_test_fail_commit_call) return (NTSTATUS)1;
    return 0;
}

static NTSTATUS
mvdm_host_suballoc_test_fixture_decommit(
    ULONG address,
    ULONG size
    )
{
    if (size != 4096u || address < 0x120000u) return (NTSTATUS)1;
    mvdm_host_suballoc_test_decommit_calls += 1u;
    if (mvdm_host_suballoc_test_decommit_calls == mvdm_host_suballoc_test_fail_decommit_call) return (NTSTATUS)1;
    return 0;
}

static VOID
mvdm_host_suballoc_test_fixture_move(
    ULONG destination,
    ULONG source,
    ULONG size
    )
{
    if (destination < MVDM_HOST_SUBALLOC_TEST_TEST_BASE || source < MVDM_HOST_SUBALLOC_TEST_TEST_BASE ||
        size > MVDM_HOST_SUBALLOC_TEST_TEST_SIZE || destination - MVDM_HOST_SUBALLOC_TEST_TEST_BASE > MVDM_HOST_SUBALLOC_TEST_TEST_SIZE - size ||
        source - MVDM_HOST_SUBALLOC_TEST_TEST_BASE > MVDM_HOST_SUBALLOC_TEST_TEST_SIZE - size) abort();
    mvdm_host_suballoc_test_move_source = source;
    mvdm_host_suballoc_test_move_destination = destination;
    mvdm_host_suballoc_test_move_size = size;
    if (destination != source && size != 0u) mvdm_host_suballoc_test_move_calls += 1u;
    memmove(mvdm_host_suballoc_test_backing + destination - MVDM_HOST_SUBALLOC_TEST_TEST_BASE,
        mvdm_host_suballoc_test_backing + source - MVDM_HOST_SUBALLOC_TEST_TEST_BASE, size);
}

static PVOID mvdm_host_suballoc_test_fresh_pool(void)
{
    mvdm_host_suballoc_test_commit_calls = mvdm_host_suballoc_test_decommit_calls = mvdm_host_suballoc_test_move_calls = 0;
    mvdm_host_suballoc_test_fail_commit_call = mvdm_host_suballoc_test_fail_decommit_call = 0;
    mvdm_host_suballoc_test_move_source = mvdm_host_suballoc_test_move_destination = mvdm_host_suballoc_test_move_size = 0;
    memset(mvdm_host_suballoc_test_backing, 0, sizeof(mvdm_host_suballoc_test_backing));
    return SAInitialize(MVDM_HOST_SUBALLOC_TEST_TEST_BASE, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, mvdm_host_suballoc_test_fixture_commit,
        mvdm_host_suballoc_test_fixture_decommit, mvdm_host_suballoc_test_fixture_move);
}

static int mvdm_host_suballoc_test_capacity(PVOID pool, ULONG expected_free, ULONG expected_largest)
{
    ULONG available, largest;
    return SAQueryFree(pool, &available, &largest) &&
        available == expected_free && largest == expected_largest;
}

static void mvdm_host_suballoc_test_fill_pattern(ULONG address, ULONG size)
{
    ULONG i;
    for (i = 0; i < size; ++i)
        mvdm_host_suballoc_test_backing[address - MVDM_HOST_SUBALLOC_TEST_TEST_BASE + i] = (unsigned char)(i * 37u + i / 251u);
}

static int mvdm_host_suballoc_test_pattern_intact(ULONG address, ULONG size)
{
    ULONG i;
    for (i = 0; i < size; ++i)
        if (mvdm_host_suballoc_test_backing[address - MVDM_HOST_SUBALLOC_TEST_TEST_BASE + i] !=
            (unsigned char)(i * 37u + i / 251u)) return 0;
    return 1;
}

static int mvdm_host_suballoc_test_branch_tests(void)
{
    PVOID pool;
    ULONG a, b, c, moved, i, blocks[32];

    pool = mvdm_host_suballoc_test_fresh_pool();
    MVDM_HOST_SUBALLOC_TEST_CHECK(pool != NULL);
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAAllocate(pool, 1025, &a));
    mvdm_host_suballoc_test_fill_pattern(a, 1025);
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAReallocate(pool, 1025, a, 2048, &moved) && moved == a);
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAReallocate(pool, 2048, a, 8192, &moved) && moved == a);
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_pattern_intact(a, 1025) && mvdm_host_suballoc_test_move_calls == 0);
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAReallocate(pool, 8192, a, 1024, &moved) && moved == a);
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_pattern_intact(a, 1024));
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAFree(pool, 1024, a) && mvdm_host_suballoc_test_capacity(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE));
    free(pool);
    puts("SUBALLOC_ROUND_TAIL_GROW_SHRINK_OK");

    pool = mvdm_host_suballoc_test_fresh_pool();
    MVDM_HOST_SUBALLOC_TEST_CHECK(pool != NULL);
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAAllocate(pool, 1024, &a) && SAAllocate(pool, 4096, &b) &&
        SAAllocate(pool, 1024, &c));
    MVDM_HOST_SUBALLOC_TEST_CHECK(b == a + 1024 && c == b + 4096);
    mvdm_host_suballoc_test_fill_pattern(b, 4096);
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAFree(pool, 1024, a));
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAReallocate(pool, 4096, b, 5120, &moved) && moved == a);
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_move_calls == 1 && mvdm_host_suballoc_test_move_source == b && mvdm_host_suballoc_test_move_destination == a &&
        mvdm_host_suballoc_test_move_size == 4096 && mvdm_host_suballoc_test_pattern_intact(moved, 4096));
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAFree(pool, 5120, moved) && SAFree(pool, 1024, c));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE));
    free(pool);
    puts("SUBALLOC_PRECEDING_OVERLAP_DATA_OK");

    pool = mvdm_host_suballoc_test_fresh_pool();
    MVDM_HOST_SUBALLOC_TEST_CHECK(pool != NULL);
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAAllocate(pool, 4096, &a) && SAAllocate(pool, 4096, &b));
    mvdm_host_suballoc_test_fill_pattern(a, 4096);
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAReallocate(pool, 4096, a, 8192, &moved) && moved == b + 4096);
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_move_calls == 1 && mvdm_host_suballoc_test_move_source == a && mvdm_host_suballoc_test_move_destination == moved &&
        mvdm_host_suballoc_test_move_size == 4096 && mvdm_host_suballoc_test_pattern_intact(moved, 4096));
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAFree(pool, 4096, b) && SAFree(pool, 8192, moved));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE));
    free(pool);
    puts("SUBALLOC_ELSEWHERE_DATA_OK");

    pool = mvdm_host_suballoc_test_fresh_pool();
    MVDM_HOST_SUBALLOC_TEST_CHECK(pool != NULL);
    for (i = 0; i < 32; ++i) MVDM_HOST_SUBALLOC_TEST_CHECK(SAAllocate(pool, 4096, &blocks[i]));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, 0, 0) && !SAAllocate(pool, 1024, &a));
    for (i = 0; i < 32; i += 2) MVDM_HOST_SUBALLOC_TEST_CHECK(SAFree(pool, 4096, blocks[i]));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE / 2, 4096));
    mvdm_host_suballoc_test_fill_pattern(blocks[1], 4096);
    MVDM_HOST_SUBALLOC_TEST_CHECK(!SAAllocate(pool, 8192, &a));
    MVDM_HOST_SUBALLOC_TEST_CHECK(!SAReallocate(pool, 4096, blocks[1], 12288, &moved));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_pattern_intact(blocks[1], 4096));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE / 2, 4096));
    for (i = 1; i < 32; i += 2) MVDM_HOST_SUBALLOC_TEST_CHECK(SAFree(pool, 4096, blocks[i]));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE));
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAAllocate(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, &a) && SAFree(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, a));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE));
    free(pool);
    puts("SUBALLOC_FRAGMENT_EXHAUST_FAILGROW_COALESCE_OK");

    pool = mvdm_host_suballoc_test_fresh_pool();
    MVDM_HOST_SUBALLOC_TEST_CHECK(pool != NULL);
    mvdm_host_suballoc_test_fail_commit_call = 1;
    MVDM_HOST_SUBALLOC_TEST_CHECK(!SAAllocate(pool, 4096, &a));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE));
    mvdm_host_suballoc_test_fail_commit_call = 0;
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAAllocate(pool, 4096, &a) && SAFree(pool, 4096, a));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE));
    free(pool);
    puts("SUBALLOC_FIRST_COMMIT_FAILURE_REUSE_OK");
    return 0;
}

/* Characterize original-source limitations, not product acceptance passes. */
static int mvdm_host_suballoc_test_failure_audit(void)
{
    PVOID pool;
    ULONG address;

    pool = mvdm_host_suballoc_test_fresh_pool();
    MVDM_HOST_SUBALLOC_TEST_CHECK(pool != NULL);
    mvdm_host_suballoc_test_fail_commit_call = 2;
    MVDM_HOST_SUBALLOC_TEST_CHECK(!SAAllocate(pool, 8192, &address));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_commit_calls == 2 && mvdm_host_suballoc_test_decommit_calls == 0);
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE));
    puts("LIMITATION_PARTIAL_COMMIT_NO_ROLLBACK: first page committed; bitmap free");
    free(pool);

    pool = mvdm_host_suballoc_test_fresh_pool();
    MVDM_HOST_SUBALLOC_TEST_CHECK(pool != NULL);
    MVDM_HOST_SUBALLOC_TEST_CHECK(SAAllocate(pool, MVDM_HOST_SUBALLOC_TEST_TEST_SIZE, &address));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, 0, 0));
    mvdm_host_suballoc_test_fail_decommit_call = 1;
    MVDM_HOST_SUBALLOC_TEST_CHECK(!SAFree(pool, 4096, address + 65536));
    MVDM_HOST_SUBALLOC_TEST_CHECK(mvdm_host_suballoc_test_capacity(pool, 4096, 4096));
    puts("LIMITATION_DECOMMIT_FAILURE_BITMAP_NOT_RESTORED: failed free exposes 4096 bytes");
    free(pool);
    return 0;
}

#define MVDM_HOST_SUBALLOC_TEST_XMS_POOL ((1028u - 64u) * 1024u)
static ULONG mvdm_host_suballoc_test_committed_end;
static NTSTATUS mvdm_host_suballoc_test_commit_tail(ULONG address, ULONG size)
{
    if (address != MVDM_HOST_SUBALLOC_TEST_TEST_BASE + mvdm_host_suballoc_test_committed_end || size > MVDM_HOST_SUBALLOC_TEST_XMS_POOL - mvdm_host_suballoc_test_committed_end)
        return (NTSTATUS)1;
    mvdm_host_suballoc_test_committed_end += size;
    return 0;
}

int
main(int argc, char **argv)
{
    PVOID allocation;
    ULONG initial_free;
    ULONG initial_largest;
    ULONG final_free;
    ULONG final_largest;
    ULONG first;
    ULONG second;
    ULONG grown;

    if (argc == 2 && strcmp(argv[1], "--failure-audit") == 0)
        return mvdm_host_suballoc_test_failure_audit();
    if (argc != 1) return 64;

    allocation = SAInitialize(MVDM_HOST_SUBALLOC_TEST_TEST_BASE, MVDM_HOST_SUBALLOC_TEST_XMS_POOL, mvdm_host_suballoc_test_commit_tail, mvdm_host_suballoc_test_fixture_decommit, mvdm_host_suballoc_test_fixture_move);
    MVDM_HOST_SUBALLOC_TEST_CHECK(allocation && SAAllocate(allocation, MVDM_HOST_SUBALLOC_TEST_XMS_POOL, &first));
    MVDM_HOST_SUBALLOC_TEST_CHECK(first == MVDM_HOST_SUBALLOC_TEST_TEST_BASE && mvdm_host_suballoc_test_committed_end == MVDM_HOST_SUBALLOC_TEST_XMS_POOL);
    free(allocation);
    puts("SUBALLOC_XMS_TAIL_COMMIT_OK");

    allocation = SAInitialize(0x120000u, 0x20000u, mvdm_host_suballoc_test_fixture_commit,
        mvdm_host_suballoc_test_fixture_decommit, mvdm_host_suballoc_test_fixture_move);
    if (allocation == NULL ||
        !SAQueryFree(allocation, &initial_free, &initial_largest) ||
        initial_free == 0u || initial_largest == 0u) return 1;

    if (!SAAllocate(allocation, 1024u, &first) ||
        !SAAllocate(allocation, 1024u, &second) ||
        first == second || mvdm_host_suballoc_test_commit_calls == 0u) return 2;

    if (!SAReallocate(allocation, 1024u, first, 6144u, &grown) ||
        grown == 0u || mvdm_host_suballoc_test_move_calls == 0u) return 3;

    if (!SAFree(allocation, 1024u, second) ||
        !SAFree(allocation, 6144u, grown) || mvdm_host_suballoc_test_decommit_calls == 0u ||
        !SAQueryFree(allocation, &final_free, &final_largest) ||
        final_free != initial_free || final_largest != initial_largest) return 4;

    free(allocation);
    return mvdm_host_suballoc_test_branch_tests();
}
