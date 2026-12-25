/* Exact original entry bodies; getters and downstream effects are test doubles.
 * This tests dependency distinctions, not the full VGA decoder or concurrency. */
#include <stdio.h>
#include <string.h>
#define IFN0() (void)
#define V7VGA 1
#define TRUE 1
#define YES 1
#define EGA_HI 7
#define EGA_PLANE_DISP_SIZE 65536
typedef int boolean;
typedef int DISPLAY_MODE;
typedef void (*mvdm_host_video_test_callback)(void);
typedef mvdm_host_video_test_callback T_mark_byte;
typedef mvdm_host_video_test_callback T_mark_word;
typedef mvdm_host_video_test_callback T_mark_fill;
typedef mvdm_host_video_test_callback T_mark_wfill;
typedef mvdm_host_video_test_callback T_mark_string;
static struct { mvdm_host_video_test_callback mark_byte,mark_word,mark_fill,mark_wfill,mark_string;
    mvdm_host_video_test_callback calc_update,scroll_up,scroll_down; } update_alg;
static int mvdm_host_video_test_pending;
static void simple_update(void) {}
static void dummy_scroll(void) {}
static void dummy_calc(void) {}
static void mvdm_host_video_test_original_callback(void) {}
static void set_mode_change_required(int value) { mvdm_host_video_test_pending=value; }
#include "vga_invalidate_exact.h"
static struct { int chain4,colour256,seq4,chained,seq,offset,start,length;
    int split,height,pixel,cga,index; } mvdm_host_video_test_input;
static int mvdm_host_video_test_stride,mvdm_host_video_test_wrap,mvdm_host_video_test_wrap_writes,mvdm_host_video_test_split_used,mvdm_host_video_test_scan200,mvdm_host_video_test_applied,mvdm_host_video_test_paint_height;
static DISPLAY_MODE choose_mode[2]={3,5};
static char mvdm_host_video_test_effects[8];
static unsigned mvdm_host_video_test_effect_count,mvdm_host_video_test_checks;
#define note_entrance0(x) ((void)0)
#define get_chain4_mode() mvdm_host_video_test_input.chain4
#define get_256_colour_mode() mvdm_host_video_test_input.colour256
#define get_seq_chain4_mode() mvdm_host_video_test_input.seq4
#define CHAIN2 1
static struct { int chain; } EGA_CPU;
#define set_memory_chained(val) (mvdm_host_video_test_input.chained=(val))
#define get_memory_chained() mvdm_host_video_test_input.chained
#define get_seq_chain_mode() mvdm_host_video_test_input.seq
#define get_actual_offset_per_line() mvdm_host_video_test_input.offset
#define get_screen_start() mvdm_host_video_test_input.start
#define get_screen_length() mvdm_host_video_test_input.length
#define get_screen_split() mvdm_host_video_test_input.split
#define get_screen_height() mvdm_host_video_test_input.height
#define get_pc_pix_height() mvdm_host_video_test_input.pixel
#define is_it_cga() mvdm_host_video_test_input.cga
#define get_munged_index() mvdm_host_video_test_input.index
static void set_offset_per_line_recal(int value) { mvdm_host_video_test_stride=value; }
static void set_screen_can_wrap(int value) { mvdm_host_video_test_wrap=value; ++mvdm_host_video_test_wrap_writes; }
static void set_split_screen_used(int value) { mvdm_host_video_test_split_used=value; }
static void set_200_scan_lines(int value) { mvdm_host_video_test_scan200=value; }
static void mvdm_host_video_test_effect(char value) { mvdm_host_video_test_effects[mvdm_host_video_test_effect_count++]=value; mvdm_host_video_test_effects[mvdm_host_video_test_effect_count]=0; }
static void set_up_screen_ptr(void) { mvdm_host_video_test_effect('P'); }
static void set_update_routine(int mode) { mvdm_host_video_test_applied=mode; mvdm_host_video_test_effect('U'); }
static void host_set_paint_routine(int mode,int height) {
    if(mode!=mvdm_host_video_test_applied) mvdm_host_video_test_applied=-1;
    mvdm_host_video_test_paint_height=height;
    mvdm_host_video_test_effect('H');
}
static void screen_refresh_required(void) { mvdm_host_video_test_effect('R'); }
#include "vga_apply_exact.h"
#define MVDM_HOST_VIDEO_TEST_CHECK(x) do { ++mvdm_host_video_test_checks; if(!(x)) { fprintf(stderr,"line%u: %s\n",__LINE__,#x); return 1; } } while(0)
static void mvdm_host_video_test_reset_input(void) {
    EGA_CPU.chain=0; memset(&mvdm_host_video_test_input,0,sizeof(mvdm_host_video_test_input)); mvdm_host_video_test_input.offset=80;mvdm_host_video_test_input.length=4000;
    mvdm_host_video_test_input.height=400;mvdm_host_video_test_input.split=400;mvdm_host_video_test_input.pixel=2;
    mvdm_host_video_test_effect_count=0;mvdm_host_video_test_effects[0]=0;mvdm_host_video_test_wrap=99;mvdm_host_video_test_wrap_writes=0;
}
static int mvdm_host_video_test_application(int expected_stride,int expected_wrap,int writes,int split,int scan,int mode) {
    MVDM_HOST_VIDEO_TEST_CHECK(choose_vga_display_mode());
    MVDM_HOST_VIDEO_TEST_CHECK(mvdm_host_video_test_stride==expected_stride && mvdm_host_video_test_wrap==expected_wrap && mvdm_host_video_test_wrap_writes==writes);
    MVDM_HOST_VIDEO_TEST_CHECK(mvdm_host_video_test_split_used==split && mvdm_host_video_test_scan200==scan && mvdm_host_video_test_applied==mode);
    MVDM_HOST_VIDEO_TEST_CHECK(mvdm_host_video_test_paint_height==mvdm_host_video_test_input.height && !strcmp(mvdm_host_video_test_effects,"PUHR"));
    return 0;
}
/* CHAIN2 stores one character/attribute pair per eight bytes. */
typedef unsigned char byte;
typedef unsigned short USHORT;
typedef unsigned int IU32;
#define IFN5(A,a,B,b,C,c,D,d,E,e) (A a,B b,C c,D d,E e)
#define VGG 1
#define get_chars_per_line() 5
#define get_host_char_height() 16
#define get_offset_per_line() 12
static int mvdm_host_video_test_records,mvdm_host_video_test_dirty_y,mvdm_host_video_test_dirty_x,mvdm_host_video_test_dirty_length,mvdm_host_video_test_dirty_offset;
#define get_dirty_rec_total() mvdm_host_video_test_records
#define add_dirty_rec(y,x,len,off,unused) do { ++mvdm_host_video_test_records; mvdm_host_video_test_dirty_y=(y); mvdm_host_video_test_dirty_x=(x); mvdm_host_video_test_dirty_length=(len); mvdm_host_video_test_dirty_offset=(off); } while(0)
#include "vga_text_exact.h"
static int mvdm_host_video_test_text_damage(void) {
    USHORT cells[12][4], copy[12];
    int first,last,i;
    memset(cells,0xa5,sizeof(cells));
    for(i=0;i<12;++i) copy[i]=cells[i][0]=(USHORT)(0x4100+i);
    copy[5]=copy[11]=0; /* Pitch padding must be ignored. */
    MVDM_HOST_VIDEO_TEST_CHECK(ega_text_find_dirty_lines((byte *)copy,(byte *)cells,3,5,44)==0);
    for(first=0;first<5;++first) for(last=first;last<5;++last) {
        copy[6+first]^=0x100;
        copy[6+last]^=1;
        mvdm_host_video_test_records=0;
        MVDM_HOST_VIDEO_TEST_CHECK(ega_text_find_dirty_lines((byte *)copy,(byte *)cells,3,5,44)==1);
        MVDM_HOST_VIDEO_TEST_CHECK(mvdm_host_video_test_dirty_y==64 && mvdm_host_video_test_dirty_x==first*4 && mvdm_host_video_test_dirty_offset==68);
        MVDM_HOST_VIDEO_TEST_CHECK(mvdm_host_video_test_dirty_length==2*(last-first+1));
        copy[6+first]^=0x100;
        copy[6+last]^=1;
    }
    return 0;
}
int main(void) {
    if(mvdm_host_video_test_text_damage())return 1;
    update_alg.mark_byte=update_alg.mark_word=update_alg.mark_fill=mvdm_host_video_test_original_callback;
    update_alg.mark_wfill=update_alg.mark_string=mvdm_host_video_test_original_callback;
    update_alg.calc_update=update_alg.scroll_up=update_alg.scroll_down=mvdm_host_video_test_original_callback;
    flag_mode_change_required();
    MVDM_HOST_VIDEO_TEST_CHECK(mvdm_host_video_test_pending && update_alg.mark_byte==simple_update && update_alg.mark_word==simple_update);
    MVDM_HOST_VIDEO_TEST_CHECK(update_alg.mark_fill==simple_update && update_alg.mark_wfill==simple_update && update_alg.mark_string==simple_update);
    MVDM_HOST_VIDEO_TEST_CHECK(update_alg.scroll_up==dummy_scroll && update_alg.scroll_down==dummy_scroll);
    MVDM_HOST_VIDEO_TEST_CHECK(update_alg.calc_update==mvdm_host_video_test_original_callback);
    /* Same geometry cannot imply unchanged callback state after invalidation. */
    mvdm_host_video_test_pending=0; reset_paint_routines();
    MVDM_HOST_VIDEO_TEST_CHECK(mvdm_host_video_test_pending && update_alg.calc_update==dummy_calc);
    MVDM_HOST_VIDEO_TEST_CHECK(update_alg.scroll_up==dummy_scroll && update_alg.scroll_down==dummy_scroll);
    mvdm_host_video_test_reset_input(); if(mvdm_host_video_test_application(80,0,1,0,1,3))return 1;
    mvdm_host_video_test_reset_input(); mvdm_host_video_test_input.chain4=1; if(mvdm_host_video_test_application(320,0,1,0,1,3))return 1;
    mvdm_host_video_test_reset_input(); EGA_CPU.chain=CHAIN2; if(mvdm_host_video_test_application(160,0,1,0,1,3))return 1;
    mvdm_host_video_test_reset_input(); mvdm_host_video_test_input.colour256=1;mvdm_host_video_test_input.seq4=1; if(mvdm_host_video_test_application(320,99,0,0,1,3))return 1;
    /* A 256-colour plane still has 64 KiB when odd/even CPU votes remain set. */
    mvdm_host_video_test_reset_input(); mvdm_host_video_test_input.colour256=1;EGA_CPU.chain=CHAIN2;mvdm_host_video_test_input.start=63000;
    if(mvdm_host_video_test_application(80,1,1,0,1,3))return 1;
    mvdm_host_video_test_reset_input(); mvdm_host_video_test_input.colour256=1;EGA_CPU.chain=CHAIN2;mvdm_host_video_test_input.start=65536-mvdm_host_video_test_input.length;
    if(mvdm_host_video_test_application(80,0,1,0,1,3))return 1;
    mvdm_host_video_test_reset_input(); mvdm_host_video_test_input.seq=1; if(mvdm_host_video_test_application(80,99,0,0,1,3))return 1;
    mvdm_host_video_test_reset_input(); mvdm_host_video_test_input.start=64000; if(mvdm_host_video_test_application(80,1,1,0,1,3))return 1;
    mvdm_host_video_test_reset_input(); mvdm_host_video_test_input.split=200;mvdm_host_video_test_input.pixel=1;mvdm_host_video_test_input.index=1; if(mvdm_host_video_test_application(80,0,1,1,0,5))return 1;
    mvdm_host_video_test_reset_input(); mvdm_host_video_test_input.cga=1;mvdm_host_video_test_input.length=0x4001; if(mvdm_host_video_test_application(80,0,1,0,1,7))return 1;
    printf("VGA_APPLICATION_PASS checks=%u invalidation_entries=2 mode_cases=10 geometry_height=400 original_bodies=4 chain2_spans=15 downstream_stubs=1\n",mvdm_host_video_test_checks);
    return 0;
}
