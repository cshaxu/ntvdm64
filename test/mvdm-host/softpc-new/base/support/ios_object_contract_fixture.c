/* Actual ios.obj routing under controlled CPU and VDD-lookup boundaries.
 * No hardware, guest, port instruction or device emulator is substituted. */
#include <stdio.h>
#include <string.h>
#include "insignia.h"
#include "ios.h"
#include "mvdm-host/softpc.new/base/ccpu386/in.h"
#include "mvdm-host/softpc.new/base/ccpu386/out.h"

#ifndef MVDM_IO_EXPECT_WORD_BYTES
#define MVDM_IO_EXPECT_WORD_BYTES 2
#endif
typedef char mvdm_host_support_test_io_word_abi[(sizeof(word) == MVDM_IO_EXPECT_WORD_BYTES) ? 1 : -1];
typedef char mvdm_host_support_test_io_port_abi[(sizeof(io_addr) == 2 && sizeof(IU32) == 4 && sizeof(void *) == 4) ? 1 : -1];
extern void io_define_ind_routine(half_word, void (*)(io_addr, IU32 *), void (*)(io_addr, IU32 *, word));
extern void io_define_outd_routine(half_word, void (*)(io_addr, IU32), void (*)(io_addr, IU32 *, word));
extern void (*Ios_insd_function[])(io_addr, IU32 *, word);
extern void (*Ios_outsd_function[])(io_addr, IU32 *, word);
extern void (**get_inb_ptr(io_addr))(io_addr, half_word *);

static unsigned mvdm_host_support_test_checks, mvdm_host_support_test_failures, mvdm_host_support_test_callbacks, mvdm_host_support_test_used, mvdm_host_support_test_virtual_calls;
static struct { io_addr port; IU32 value; unsigned adapter; } mvdm_host_support_test_trace[64];
static int mvdm_host_support_test_virtual_mode, mvdm_host_support_test_virtual_output;
static io_addr mvdm_host_support_test_virtual_port;
static IU8 mvdm_host_support_test_virtual_width;
static IU32 mvdm_host_support_test_virtual_value;
#define MVDM_HOST_SUPPORT_TEST_A SPARE_ADAPTER1
#define MVDM_HOST_SUPPORT_TEST_B SPARE_ADAPTER2
#define MVDM_HOST_SUPPORT_TEST_P ((io_addr)0x240)
#define MVDM_HOST_SUPPORT_TEST_CHECK(x) do { ++mvdm_host_support_test_checks; if (!(x)) { ++mvdm_host_support_test_failures; fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); } } while (0)

/* No dynamically registered VDD in this routing-only fixture. */
BOOL HostUndefinedIo(WORD port)
{
    (void)port;
    return FALSE;
}
IBOOL c_IOVirtualised(io_addr port, IU32 *value, LIN_ADDR offset, IU8 width)
{
    (void)offset;
    ++mvdm_host_support_test_virtual_calls;
    mvdm_host_support_test_virtual_port = port; mvdm_host_support_test_virtual_width = width;
    if (!mvdm_host_support_test_virtual_mode) return 0;
    if (mvdm_host_support_test_virtual_output) mvdm_host_support_test_virtual_value = *value;
    else *value = 0xa1b2c3d4UL;
    return 1;
}
static void mvdm_host_support_test_note(io_addr port, IU32 value, unsigned adapter)
{
    ++mvdm_host_support_test_callbacks;
    if (mvdm_host_support_test_used < sizeof(mvdm_host_support_test_trace)/sizeof(mvdm_host_support_test_trace[0])) {
        mvdm_host_support_test_trace[mvdm_host_support_test_used].port=port; mvdm_host_support_test_trace[mvdm_host_support_test_used].value=value; mvdm_host_support_test_trace[mvdm_host_support_test_used].adapter=adapter;
    }
    ++mvdm_host_support_test_used;
}
static void mvdm_host_support_test_read_a(io_addr port, half_word *value) { *value=(half_word)(0x10+(port&15)); mvdm_host_support_test_note(port,*value,MVDM_HOST_SUPPORT_TEST_A); }
static void mvdm_host_support_test_read_b(io_addr port, half_word *value) { *value=(half_word)(0x80+(port&15)); mvdm_host_support_test_note(port,*value,MVDM_HOST_SUPPORT_TEST_B); }
static void mvdm_host_support_test_write_a(io_addr port, half_word value) { mvdm_host_support_test_note(port,value,MVDM_HOST_SUPPORT_TEST_A); }
static void mvdm_host_support_test_write_b(io_addr port, half_word value) { mvdm_host_support_test_note(port,value,MVDM_HOST_SUPPORT_TEST_B); }
static void mvdm_host_support_test_read_new(io_addr port, half_word *value) { *value=0xee; mvdm_host_support_test_note(port,*value,MVDM_HOST_SUPPORT_TEST_A); }
static void mvdm_host_support_test_swap_read(io_addr port, half_word *value) { *value=0x55; mvdm_host_support_test_note(port,*value,MVDM_HOST_SUPPORT_TEST_A); io_redefine_inb(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_read_new); }
static void mvdm_host_support_test_read_word(io_addr port, word *value) { *value=0x7654; mvdm_host_support_test_note(port,*value,MVDM_HOST_SUPPORT_TEST_A); }
static void mvdm_host_support_test_write_word(io_addr port, word value) { mvdm_host_support_test_note(port,value,MVDM_HOST_SUPPORT_TEST_A); }
static void mvdm_host_support_test_read_dword(io_addr port, IU32 *value) { *value=0x12345678UL; mvdm_host_support_test_note(port,*value,MVDM_HOST_SUPPORT_TEST_A); }
static void mvdm_host_support_test_write_dword(io_addr port, IU32 value) { mvdm_host_support_test_note(port,value,MVDM_HOST_SUPPORT_TEST_A); }

int main(void)
{
    half_word bv, bytes[5]; word wv, words[4]; IU32 dv, dwords[4];
    unsigned i, before;
    io_init();
    inb(MVDM_HOST_SUPPORT_TEST_P,&bv); MVDM_HOST_SUPPORT_TEST_CHECK(bv==0xff);
    inw(MVDM_HOST_SUPPORT_TEST_P,&wv); MVDM_HOST_SUPPORT_TEST_CHECK(wv==0xffff);
    ind(MVDM_HOST_SUPPORT_TEST_P,&dv); MVDM_HOST_SUPPORT_TEST_CHECK(dv==0xffffffffUL);
    io_define_inb(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_read_a); io_define_inb(MVDM_HOST_SUPPORT_TEST_B,mvdm_host_support_test_read_b);
    io_define_outb(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_write_a); io_define_outb(MVDM_HOST_SUPPORT_TEST_B,mvdm_host_support_test_write_b);
    for (i=0;i<4;++i) MVDM_HOST_SUPPORT_TEST_CHECK(io_connect_port((io_addr)(MVDM_HOST_SUPPORT_TEST_P+i),(half_word)((i&1)?MVDM_HOST_SUPPORT_TEST_B:MVDM_HOST_SUPPORT_TEST_A),IO_READ_WRITE));
    mvdm_host_support_test_used=0; inw(MVDM_HOST_SUPPORT_TEST_P,&wv); MVDM_HOST_SUPPORT_TEST_CHECK(wv==0x8110 && mvdm_host_support_test_used==2);
    MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_trace[0].port==MVDM_HOST_SUPPORT_TEST_P && mvdm_host_support_test_trace[1].port==MVDM_HOST_SUPPORT_TEST_P+1 && mvdm_host_support_test_trace[0].adapter==MVDM_HOST_SUPPORT_TEST_A && mvdm_host_support_test_trace[1].adapter==MVDM_HOST_SUPPORT_TEST_B);
    mvdm_host_support_test_used=0; ind(MVDM_HOST_SUPPORT_TEST_P,&dv); MVDM_HOST_SUPPORT_TEST_CHECK(dv==0x83128110UL && mvdm_host_support_test_used==4);
    for(i=0;i<4;++i) MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_trace[i].port==MVDM_HOST_SUPPORT_TEST_P+i);
    mvdm_host_support_test_used=0; outw(MVDM_HOST_SUPPORT_TEST_P,0x1234); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==2 && mvdm_host_support_test_trace[0].value==0x34 && mvdm_host_support_test_trace[1].value==0x12);
    mvdm_host_support_test_used=0; outd(MVDM_HOST_SUPPORT_TEST_P,0x44332211UL); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==4);
    for(i=0;i<4;++i) MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_trace[i].port==MVDM_HOST_SUPPORT_TEST_P+i && mvdm_host_support_test_trace[i].value==((0x44332211UL>>(i*8))&255));

    /* String operations repeat one port; guard cells check the write extent. */
    memset(bytes,0xa5,sizeof(bytes)); mvdm_host_support_test_used=0; Ios_insb_function[MVDM_HOST_SUPPORT_TEST_A](MVDM_HOST_SUPPORT_TEST_P,bytes+1,3);
    MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==3 && bytes[0]==0xa5 && bytes[4]==0xa5);
    for(i=0;i<3;++i) MVDM_HOST_SUPPORT_TEST_CHECK(bytes[i+1]==0x10 && mvdm_host_support_test_trace[i].port==MVDM_HOST_SUPPORT_TEST_P);
    before=mvdm_host_support_test_callbacks; Ios_insb_function[MVDM_HOST_SUPPORT_TEST_A](MVDM_HOST_SUPPORT_TEST_P,bytes+1,0); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_callbacks==before);
    memset(words,0xa5,sizeof(words)); mvdm_host_support_test_used=0; Ios_insw_function[MVDM_HOST_SUPPORT_TEST_A](MVDM_HOST_SUPPORT_TEST_P,words+1,2);
    MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==4 && words[0]==0xa5a5 && words[3]==0xa5a5 && words[1]==0x8110 && words[2]==0x8110);
    memset(dwords,0xa5,sizeof(dwords)); mvdm_host_support_test_used=0; Ios_insd_function[MVDM_HOST_SUPPORT_TEST_A](MVDM_HOST_SUPPORT_TEST_P,dwords+1,2);
    MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==8 && dwords[0]==0xa5a5a5a5UL && dwords[3]==0xa5a5a5a5UL && dwords[1]==0x83128110UL && dwords[2]==0x83128110UL);
    mvdm_host_support_test_used=0; Ios_outsb_function[MVDM_HOST_SUPPORT_TEST_A](MVDM_HOST_SUPPORT_TEST_P,bytes+1,3); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==3);
    for(i=0;i<3;++i) MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_trace[i].port==MVDM_HOST_SUPPORT_TEST_P && mvdm_host_support_test_trace[i].value==bytes[i+1]);
    mvdm_host_support_test_used=0; Ios_outsw_function[MVDM_HOST_SUPPORT_TEST_A](MVDM_HOST_SUPPORT_TEST_P,words+1,2); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==4);
    mvdm_host_support_test_used=0; Ios_outsd_function[MVDM_HOST_SUPPORT_TEST_A](MVDM_HOST_SUPPORT_TEST_P,dwords+1,2); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==8);

    io_define_in_routines(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_read_a,mvdm_host_support_test_read_word,NULL,NULL);
    io_define_out_routines(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_write_a,mvdm_host_support_test_write_word,NULL,NULL);
    mvdm_host_support_test_used=0; inw(MVDM_HOST_SUPPORT_TEST_P,&wv); MVDM_HOST_SUPPORT_TEST_CHECK(wv==0x7654 && mvdm_host_support_test_used==1);
    mvdm_host_support_test_used=0; outw(MVDM_HOST_SUPPORT_TEST_P,0xabcd); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==1 && mvdm_host_support_test_trace[0].value==0xabcd);
    io_define_ind_routine(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_read_dword,NULL); io_define_outd_routine(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_write_dword,NULL);
    /* Only SFELLOW CCPU uses direct dword slots; the NT profile splits words. */
    mvdm_host_support_test_used=0; Ios_ind_function[MVDM_HOST_SUPPORT_TEST_A](MVDM_HOST_SUPPORT_TEST_P,&dv); MVDM_HOST_SUPPORT_TEST_CHECK(dv==0x12345678UL && mvdm_host_support_test_used==1);
    mvdm_host_support_test_used=0; Ios_outd_function[MVDM_HOST_SUPPORT_TEST_A](MVDM_HOST_SUPPORT_TEST_P,0x87654321UL); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==1 && mvdm_host_support_test_trace[0].value==0x87654321UL);
    mvdm_host_support_test_used=0; IN32(&dv,MVDM_HOST_SUPPORT_TEST_P); MVDM_HOST_SUPPORT_TEST_CHECK(dv==0x83ff81ffUL && mvdm_host_support_test_used==2);
    mvdm_host_support_test_used=0; OUT32(MVDM_HOST_SUPPORT_TEST_P,0x87654321UL); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==2 && mvdm_host_support_test_trace[0].value==0x43 && mvdm_host_support_test_trace[1].value==0x87);
    mvdm_host_support_test_used=0; ind(MVDM_HOST_SUPPORT_TEST_P,&dv); MVDM_HOST_SUPPORT_TEST_CHECK(dv==0x83ff81ffUL && mvdm_host_support_test_used==2);
    mvdm_host_support_test_used=0; outd(MVDM_HOST_SUPPORT_TEST_P,0x87654321UL); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==2 && mvdm_host_support_test_trace[0].value==0x43 && mvdm_host_support_test_trace[1].value==0x87);
    io_define_inb(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_read_a); io_define_outb(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_write_a);

    /* Separate read/write owners, followed by the NT whole-port disconnect. */
    MVDM_HOST_SUPPORT_TEST_CHECK(io_connect_port(MVDM_HOST_SUPPORT_TEST_P,MVDM_HOST_SUPPORT_TEST_A,IO_READ)); MVDM_HOST_SUPPORT_TEST_CHECK(io_connect_port(MVDM_HOST_SUPPORT_TEST_P,MVDM_HOST_SUPPORT_TEST_B,IO_WRITE));
    mvdm_host_support_test_used=0; inb(MVDM_HOST_SUPPORT_TEST_P,&bv); outb(MVDM_HOST_SUPPORT_TEST_P,0x49); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==2 && mvdm_host_support_test_trace[0].adapter==MVDM_HOST_SUPPORT_TEST_A && mvdm_host_support_test_trace[1].adapter==MVDM_HOST_SUPPORT_TEST_B);
    io_disconnect_port(MVDM_HOST_SUPPORT_TEST_P,SPARE_ADAPTER3);
    inb(MVDM_HOST_SUPPORT_TEST_P,&bv); MVDM_HOST_SUPPORT_TEST_CHECK(bv==0x10);
    io_disconnect_port(MVDM_HOST_SUPPORT_TEST_P,MVDM_HOST_SUPPORT_TEST_A); before=mvdm_host_support_test_callbacks; inb(MVDM_HOST_SUPPORT_TEST_P,&bv); outb(MVDM_HOST_SUPPORT_TEST_P,0x51);
    MVDM_HOST_SUPPORT_TEST_CHECK(bv==0xff && mvdm_host_support_test_callbacks==before);

    MVDM_HOST_SUPPORT_TEST_CHECK(io_connect_port(MVDM_HOST_SUPPORT_TEST_P,MVDM_HOST_SUPPORT_TEST_A,IO_READ_WRITE));
    MVDM_HOST_SUPPORT_TEST_CHECK(get_inb_ptr(MVDM_HOST_SUPPORT_TEST_P)==&Ios_inb_function[MVDM_HOST_SUPPORT_TEST_A]);
    io_redefine_inb(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_swap_read); mvdm_host_support_test_used=0; Ios_insb_function[MVDM_HOST_SUPPORT_TEST_A](MVDM_HOST_SUPPORT_TEST_P,bytes+1,3);
    MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==3 && bytes[1]==0x55 && bytes[2]==0x55 && bytes[3]==0x55);
    inb(MVDM_HOST_SUPPORT_TEST_P,&bv); MVDM_HOST_SUPPORT_TEST_CHECK(bv==0xee); /* Original string loop snapshots its callback. */
    io_define_inb(MVDM_HOST_SUPPORT_TEST_A,mvdm_host_support_test_read_a);

    MVDM_HOST_SUPPORT_TEST_CHECK(io_connect_port(0xffff,MVDM_HOST_SUPPORT_TEST_A,IO_READ)); MVDM_HOST_SUPPORT_TEST_CHECK(io_connect_port(0,MVDM_HOST_SUPPORT_TEST_B,IO_READ));
    mvdm_host_support_test_used=0; inw(0xffff,&wv); MVDM_HOST_SUPPORT_TEST_CHECK(wv==0x801f && mvdm_host_support_test_used==2 && mvdm_host_support_test_trace[0].port==0xffff && mvdm_host_support_test_trace[1].port==0);

    mvdm_host_support_test_virtual_mode=1; mvdm_host_support_test_virtual_output=0; before=mvdm_host_support_test_callbacks;
    inb(MVDM_HOST_SUPPORT_TEST_P,&bv); MVDM_HOST_SUPPORT_TEST_CHECK(bv==0xd4 && mvdm_host_support_test_virtual_width==1 && mvdm_host_support_test_virtual_port==MVDM_HOST_SUPPORT_TEST_P);
    inw(MVDM_HOST_SUPPORT_TEST_P,&wv); MVDM_HOST_SUPPORT_TEST_CHECK(wv==0xc3d4 && mvdm_host_support_test_virtual_width==2);
    ind(MVDM_HOST_SUPPORT_TEST_P,&dv); MVDM_HOST_SUPPORT_TEST_CHECK(dv==0xa1b2c3d4UL && mvdm_host_support_test_virtual_width==4);
    mvdm_host_support_test_virtual_output=1;
    outb(MVDM_HOST_SUPPORT_TEST_P,0x12); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_virtual_value==0x12 && mvdm_host_support_test_virtual_width==1);
    outw(MVDM_HOST_SUPPORT_TEST_P,0x3456); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_virtual_value==0x3456 && mvdm_host_support_test_virtual_width==2);
    outd(MVDM_HOST_SUPPORT_TEST_P,0x789abcdeUL); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_virtual_value==0x789abcdeUL && mvdm_host_support_test_virtual_width==4);
    MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_callbacks==before);
    /* The CCPU leaves avoid recursively re-entering the virtualisation shim. */
    before=mvdm_host_support_test_virtual_calls;
    IN8(&dv,MVDM_HOST_SUPPORT_TEST_P); MVDM_HOST_SUPPORT_TEST_CHECK(dv==0x10);
    IN16(&dv,MVDM_HOST_SUPPORT_TEST_P); MVDM_HOST_SUPPORT_TEST_CHECK(dv==0x8110);
    IN32(&dv,MVDM_HOST_SUPPORT_TEST_P); MVDM_HOST_SUPPORT_TEST_CHECK(dv==0x83128110UL);
    mvdm_host_support_test_used=0; OUT8(MVDM_HOST_SUPPORT_TEST_P,0x21); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==1 && mvdm_host_support_test_trace[0].value==0x21);
    mvdm_host_support_test_used=0; OUT16(MVDM_HOST_SUPPORT_TEST_P,0x4321); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==2);
    mvdm_host_support_test_used=0; OUT32(MVDM_HOST_SUPPORT_TEST_P,0x87654321UL); MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_used==4);
    MVDM_HOST_SUPPORT_TEST_CHECK(mvdm_host_support_test_virtual_calls==before);
    mvdm_host_support_test_virtual_mode=0; io_init(); inb(MVDM_HOST_SUPPORT_TEST_P,&bv); MVDM_HOST_SUPPORT_TEST_CHECK(bv==0xff);
    MVDM_HOST_SUPPORT_TEST_CHECK(io_connect_port(MVDM_HOST_SUPPORT_TEST_P,MVDM_HOST_SUPPORT_TEST_A,IO_READ)); inb(MVDM_HOST_SUPPORT_TEST_P,&bv); MVDM_HOST_SUPPORT_TEST_CHECK(bv==0x10);
    printf("IOS_OBJECT_CONTRACT checks=%u failures=%u callbacks=%u\n",mvdm_host_support_test_checks,mvdm_host_support_test_failures,mvdm_host_support_test_callbacks);
    return mvdm_host_support_test_failures?1:0;
}
