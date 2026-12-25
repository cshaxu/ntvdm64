/* Isolated real xmsMoveBlock caller; memory and termination seams only.
 * This proves leaf control flow, not real CPU or product shutdown. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>
static unsigned char mvdm_host_xms_486_test_memory[131072];
static uint16_t mvdm_host_xms_486_test_ax;
static unsigned mvdm_host_xms_486_test_bytes_moved, mvdm_host_xms_486_test_terminated, mvdm_host_xms_486_test_checks, mvdm_host_xms_486_test_failures;
static int mvdm_host_xms_486_test_reject_descriptor;
enum { MVDM_HOST_XMS_486_TEST_READ_ONLY = 0x4000, MVDM_HOST_XMS_486_TEST_WRITE_ONLY = 0x5000 };
static jmp_buf mvdm_host_xms_486_test_escape;
UINT VdmExitCode;
PVOID ExtMemSA;
void xmsMoveBlock(void);
USHORT getSS(void) { return 0; }
USHORT getBP(void) { return 0x100; }
void setAX(USHORT value) { mvdm_host_xms_486_test_ax=value; }
void fixture_unexpected(void) { abort(); }
void TerminateVDM(void) { ++mvdm_host_xms_486_test_terminated; longjmp(mvdm_host_xms_486_test_escape,1); }
int mvdm_softpc_guest_memory_range_valid(uint32_t a,uint32_t n,int write)
{
    if (a > sizeof(mvdm_host_xms_486_test_memory) || n > sizeof(mvdm_host_xms_486_test_memory) - a) return 0;
    return a != (write ? MVDM_HOST_XMS_486_TEST_READ_ONLY : MVDM_HOST_XMS_486_TEST_WRITE_ONLY);
}
int mvdm_softpc_guest_memory_copy_from(uint32_t a,uint8_t *out,uint32_t n)
{
    if(mvdm_host_xms_486_test_reject_descriptor || !mvdm_softpc_guest_memory_range_valid(a,n,0)) return 0;
    memcpy(out,mvdm_host_xms_486_test_memory+a,n); return 1;
}
void c_sas_move_bytes_forward(uint32_t src,uint32_t dst,uint32_t n)
{
    uint32_t i;
    mvdm_host_xms_486_test_bytes_moved += n;
    if (src > sizeof(mvdm_host_xms_486_test_memory) || n > sizeof(mvdm_host_xms_486_test_memory) - src ||
        dst > sizeof(mvdm_host_xms_486_test_memory) || n > sizeof(mvdm_host_xms_486_test_memory) - dst) return;
    for (i = 0; i < n; ++i) mvdm_host_xms_486_test_memory[dst+i] = mvdm_host_xms_486_test_memory[src+i];
}
static void mvdm_host_xms_486_test_descriptor(uint32_t dst,uint32_t src,uint32_t words)
{ memcpy(mvdm_host_xms_486_test_memory+0xf4,&dst,4);memcpy(mvdm_host_xms_486_test_memory+0xf8,&src,4);memcpy(mvdm_host_xms_486_test_memory+0xfc,&words,4); }
#define MVDM_HOST_XMS_486_TEST_CHECK(x) do { ++mvdm_host_xms_486_test_checks; if(!(x)) { ++mvdm_host_xms_486_test_failures; printf("FAIL %u %s\n",__LINE__,#x); } } while(0)
static void mvdm_host_xms_486_test_expect_rejected(uint32_t dst, uint32_t src)
{
    unsigned before = mvdm_host_xms_486_test_terminated, moved = mvdm_host_xms_486_test_bytes_moved;
    mvdm_host_xms_486_test_descriptor(dst, src, 1);
    mvdm_host_xms_486_test_memory[dst] = 0x7b;
    mvdm_host_xms_486_test_ax = 0xdead;
    VdmExitCode = ERROR_SUCCESS;
    if (setjmp(mvdm_host_xms_486_test_escape) == 0) {
        xmsMoveBlock();
        MVDM_HOST_XMS_486_TEST_CHECK(0);
    }
    MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_terminated == before + 1 && VdmExitCode == ERROR_INVALID_ADDRESS);
    MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_bytes_moved == moved && mvdm_host_xms_486_test_memory[dst] == 0x7b && mvdm_host_xms_486_test_ax == 0xdead);
}
static void mvdm_host_xms_486_test_expect_move(void)
{
    if (setjmp(mvdm_host_xms_486_test_escape) == 0) xmsMoveBlock();
    else MVDM_HOST_XMS_486_TEST_CHECK(0);
}
int main(void)
{
    unsigned i;
    for(i=0;i<64;++i) mvdm_host_xms_486_test_memory[0x1000+i]=(unsigned char)i;
    mvdm_host_xms_486_test_descriptor(0x2000,0x1000,32); mvdm_host_xms_486_test_expect_move();
    MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_ax==1 && mvdm_host_xms_486_test_bytes_moved==64 && !memcmp(mvdm_host_xms_486_test_memory+0x1000,mvdm_host_xms_486_test_memory+0x2000,64));
    mvdm_host_xms_486_test_descriptor(0x1000,0x1008,16); mvdm_host_xms_486_test_expect_move();
    MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_ax==1 && mvdm_host_xms_486_test_bytes_moved==96 && mvdm_host_xms_486_test_memory[0x1000]==8 && mvdm_host_xms_486_test_memory[0x101f]==39);
    /* Deliberately test the original forward-copy result, not memmove. */
    mvdm_host_xms_486_test_memory[0x3000]=0x61;mvdm_host_xms_486_test_memory[0x3001]=0x62;
    mvdm_host_xms_486_test_descriptor(0x3002,0x3000,4); mvdm_host_xms_486_test_expect_move();
    MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_bytes_moved==104 && mvdm_host_xms_486_test_memory[0x3008]==0x61 && mvdm_host_xms_486_test_memory[0x3009]==0x62);
    mvdm_host_xms_486_test_descriptor(0xffffffffu,0xffffffffu,0);
    mvdm_host_xms_486_test_ax=0xdead; mvdm_host_xms_486_test_expect_move();
    MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_ax==1 && mvdm_host_xms_486_test_bytes_moved==104 && mvdm_host_xms_486_test_terminated==0);
    mvdm_host_xms_486_test_memory[MVDM_HOST_XMS_486_TEST_READ_ONLY] = 0x42;
    mvdm_host_xms_486_test_memory[MVDM_HOST_XMS_486_TEST_READ_ONLY + 1] = 0x24;
    mvdm_host_xms_486_test_descriptor(MVDM_HOST_XMS_486_TEST_WRITE_ONLY, MVDM_HOST_XMS_486_TEST_READ_ONLY, 1);
    mvdm_host_xms_486_test_ax = 0xdead; mvdm_host_xms_486_test_expect_move();
    MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_ax == 1 && mvdm_host_xms_486_test_bytes_moved == 106 && !memcmp(mvdm_host_xms_486_test_memory + MVDM_HOST_XMS_486_TEST_READ_ONLY, mvdm_host_xms_486_test_memory + MVDM_HOST_XMS_486_TEST_WRITE_ONLY, 2));
    mvdm_host_xms_486_test_expect_rejected(sizeof(mvdm_host_xms_486_test_memory) - 1, 0x1000);
    mvdm_host_xms_486_test_expect_rejected(0x2000, sizeof(mvdm_host_xms_486_test_memory) - 1);
    mvdm_host_xms_486_test_expect_rejected(0x2000, MVDM_HOST_XMS_486_TEST_WRITE_ONLY);
    mvdm_host_xms_486_test_expect_rejected(MVDM_HOST_XMS_486_TEST_READ_ONLY, 0x1000);
    mvdm_host_xms_486_test_reject_descriptor = 1;
    mvdm_host_xms_486_test_expect_rejected(0x2000, 0x1000);
    printf("XMS leaf assertions=%u failures=%u terminated=%u\n",mvdm_host_xms_486_test_checks,mvdm_host_xms_486_test_failures,mvdm_host_xms_486_test_terminated);
    return mvdm_host_xms_486_test_failures?1:0;
}
