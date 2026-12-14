/* Isolated real xmsMoveBlock caller; memory and termination seams only.
 * This proves leaf control flow, not real CPU or product shutdown. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>
static unsigned char memory[131072];
static uint16_t ax;
static unsigned bytes_moved, terminated, checks, failures;
static int reject_descriptor;
enum { READ_ONLY = 0x4000, WRITE_ONLY = 0x5000 };
static jmp_buf escape;
UINT VdmExitCode;
PVOID ExtMemSA;
void xmsMoveBlock(void);
USHORT getSS(void) { return 0; }
USHORT getBP(void) { return 0x100; }
void setAX(USHORT value) { ax=value; }
void fixture_unexpected(void) { abort(); }
void TerminateVDM(void) { ++terminated; longjmp(escape,1); }
int mvdm_softpc_guest_memory_range_valid(uint32_t a,uint32_t n,int write)
{
    if (a > sizeof(memory) || n > sizeof(memory) - a) return 0;
    return a != (write ? READ_ONLY : WRITE_ONLY);
}
int mvdm_softpc_guest_memory_copy_from(uint32_t a,uint8_t *out,uint32_t n)
{
    if(reject_descriptor || !mvdm_softpc_guest_memory_range_valid(a,n,0)) return 0;
    memcpy(out,memory+a,n); return 1;
}
void c_sas_move_bytes_forward(uint32_t src,uint32_t dst,uint32_t n)
{
    uint32_t i;
    bytes_moved += n;
    if (src > sizeof(memory) || n > sizeof(memory) - src ||
        dst > sizeof(memory) || n > sizeof(memory) - dst) return;
    for (i = 0; i < n; ++i) memory[dst+i] = memory[src+i];
}
static void descriptor(uint32_t dst,uint32_t src,uint32_t words)
{ memcpy(memory+0xf4,&dst,4);memcpy(memory+0xf8,&src,4);memcpy(memory+0xfc,&words,4); }
#define CHECK(x) do { ++checks; if(!(x)) { ++failures; printf("FAIL %u %s\n",__LINE__,#x); } } while(0)
static void expect_rejected(uint32_t dst, uint32_t src)
{
    unsigned before = terminated, moved = bytes_moved;
    descriptor(dst, src, 1);
    memory[dst] = 0x7b;
    ax = 0xdead;
    VdmExitCode = ERROR_SUCCESS;
    if (setjmp(escape) == 0) {
        xmsMoveBlock();
        CHECK(0);
    }
    CHECK(terminated == before + 1 && VdmExitCode == ERROR_INVALID_ADDRESS);
    CHECK(bytes_moved == moved && memory[dst] == 0x7b && ax == 0xdead);
}
static void expect_move(void)
{
    if (setjmp(escape) == 0) xmsMoveBlock();
    else CHECK(0);
}
int main(void)
{
    unsigned i;
    for(i=0;i<64;++i) memory[0x1000+i]=(unsigned char)i;
    descriptor(0x2000,0x1000,32); expect_move();
    CHECK(ax==1 && bytes_moved==64 && !memcmp(memory+0x1000,memory+0x2000,64));
    descriptor(0x1000,0x1008,16); expect_move();
    CHECK(ax==1 && bytes_moved==96 && memory[0x1000]==8 && memory[0x101f]==39);
    /* Deliberately test the original forward-copy result, not memmove. */
    memory[0x3000]=0x61;memory[0x3001]=0x62;
    descriptor(0x3002,0x3000,4); expect_move();
    CHECK(bytes_moved==104 && memory[0x3008]==0x61 && memory[0x3009]==0x62);
    descriptor(0xffffffffu,0xffffffffu,0);
    ax=0xdead; expect_move();
    CHECK(ax==1 && bytes_moved==104 && terminated==0);
    memory[READ_ONLY] = 0x42;
    memory[READ_ONLY + 1] = 0x24;
    descriptor(WRITE_ONLY, READ_ONLY, 1);
    ax = 0xdead; expect_move();
    CHECK(ax == 1 && bytes_moved == 106 && !memcmp(memory + READ_ONLY, memory + WRITE_ONLY, 2));
    expect_rejected(sizeof(memory) - 1, 0x1000);
    expect_rejected(0x2000, sizeof(memory) - 1);
    expect_rejected(0x2000, WRITE_ONLY);
    expect_rejected(READ_ONLY, 0x1000);
    reject_descriptor = 1;
    expect_rejected(0x2000, 0x1000);
    printf("XMS leaf assertions=%u failures=%u terminated=%u\n",checks,failures,terminated);
    return failures?1:0;
}
