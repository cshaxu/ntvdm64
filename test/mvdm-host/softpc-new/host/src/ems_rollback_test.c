#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

/* Use the original EMS init/teardown with a controlled pool and page-map allocation. */
#define NT_SUCCESS(v) ((v)>=0)
#define SUCCESS 0
#define FAILURE (~SUCCESS)
#define INTEL_PAGE_SIZE 4096
typedef unsigned char UTINY;
typedef unsigned long sys_addr;
static sys_addr EM_base_address;
static BYTE *EM_pagemap_address,*EM_host_base_address;
static long EM_size;
static unsigned short EM_starting_page_no;
static int mvdm_host_host_test_live, mvdm_host_host_test_destroys, mvdm_host_host_test_fail_map, mvdm_host_host_test_fail_pool;

static NTSTATUS mvdm_softpc_ems_pool_create(sys_addr *address, ULONG size) {
    if (mvdm_host_host_test_fail_pool || mvdm_host_host_test_live || size!=0x100000) return -1;
    ++mvdm_host_host_test_live;
    *address=0x180000;
    return 0;
}

static void mvdm_softpc_ems_pool_destroy(sys_addr address) {
    if (address!=0x180000 || mvdm_host_host_test_live!=1) abort();
    --mvdm_host_host_test_live;
    ++mvdm_host_host_test_destroys;
}

static void *host_malloc(size_t size) { return mvdm_host_host_test_fail_map ? NULL : malloc(size); }
static BYTE *get_byte_addr(sys_addr offset) { return (BYTE *)(ULONG_PTR)offset; }
int host_deinitialise_EM(void);
#include "ems.inc"

int main(void) {
    mvdm_host_host_test_fail_pool=1;
    if (host_initialise_EM(1)!=FAILURE || mvdm_host_host_test_live || EM_base_address) return 1;
    mvdm_host_host_test_fail_pool=0; mvdm_host_host_test_fail_map=1;
    if (host_initialise_EM(1)!=FAILURE || mvdm_host_host_test_live || mvdm_host_host_test_destroys!=1 || EM_base_address || EM_pagemap_address) return 2;
    mvdm_host_host_test_fail_map=0;
    if (host_initialise_EM(1)!=SUCCESS || mvdm_host_host_test_live!=1 || !EM_pagemap_address || EM_size!=0x100000) return 3;
    if (host_deinitialise_EM()!=SUCCESS || host_deinitialise_EM()!=SUCCESS) return 4;
    if (mvdm_host_host_test_live || mvdm_host_host_test_destroys!=2 || EM_base_address || EM_pagemap_address || EM_size) return 5;
    puts("EMS_ROLLBACK_OK pool=1 pagemap=1 retry=1 repeated_teardown=1");
    return 0;
}
