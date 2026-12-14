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
typedef void (*callback)(void);
typedef callback T_mark_byte;
typedef callback T_mark_word;
typedef callback T_mark_fill;
typedef callback T_mark_wfill;
typedef callback T_mark_string;
static struct { callback mark_byte,mark_word,mark_fill,mark_wfill,mark_string;
    callback calc_update,scroll_up,scroll_down; } update_alg;
static int pending;
static void simple_update(void) {}
static void dummy_scroll(void) {}
static void dummy_calc(void) {}
static void original_callback(void) {}
static void set_mode_change_required(int value) { pending=value; }
#include "vga_invalidate_exact.h"
static struct { int chain4,colour256,seq4,chained,seq,offset,start,length;
    int split,height,pixel,cga,index; } input;
static int stride,wrap,wrap_writes,split_used,scan200,applied,paint_height;
static DISPLAY_MODE choose_mode[2]={3,5};
static char effects[8];
static unsigned effect_count,checks;
#define note_entrance0(x) ((void)0)
#define get_chain4_mode() input.chain4
#define get_256_colour_mode() input.colour256
#define get_seq_chain4_mode() input.seq4
#define CHAIN2 1
static struct { int chain; } EGA_CPU;
#define set_memory_chained(val) (input.chained=(val))
#define get_memory_chained() input.chained
#define get_seq_chain_mode() input.seq
#define get_actual_offset_per_line() input.offset
#define get_screen_start() input.start
#define get_screen_length() input.length
#define get_screen_split() input.split
#define get_screen_height() input.height
#define get_pc_pix_height() input.pixel
#define is_it_cga() input.cga
#define get_munged_index() input.index
static void set_offset_per_line_recal(int value) { stride=value; }
static void set_screen_can_wrap(int value) { wrap=value; ++wrap_writes; }
static void set_split_screen_used(int value) { split_used=value; }
static void set_200_scan_lines(int value) { scan200=value; }
static void effect(char value) { effects[effect_count++]=value; effects[effect_count]=0; }
static void set_up_screen_ptr(void) { effect('P'); }
static void set_update_routine(int mode) { applied=mode; effect('U'); }
static void host_set_paint_routine(int mode,int height) {
    if(mode!=applied) applied=-1;
    paint_height=height;
    effect('H');
}
static void screen_refresh_required(void) { effect('R'); }
#include "vga_apply_exact.h"
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"line%u: %s\n",__LINE__,#x); return 1; } } while(0)
static void reset_input(void) {
    EGA_CPU.chain=0; memset(&input,0,sizeof(input)); input.offset=80;input.length=4000;
    input.height=400;input.split=400;input.pixel=2;
    effect_count=0;effects[0]=0;wrap=99;wrap_writes=0;
}
static int application(int expected_stride,int expected_wrap,int writes,int split,int scan,int mode) {
    CHECK(choose_vga_display_mode());
    CHECK(stride==expected_stride && wrap==expected_wrap && wrap_writes==writes);
    CHECK(split_used==split && scan200==scan && applied==mode);
    CHECK(paint_height==input.height && !strcmp(effects,"PUHR"));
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
static int records,dirty_y,dirty_x,dirty_length,dirty_offset;
#define get_dirty_rec_total() records
#define add_dirty_rec(y,x,len,off,unused) do { ++records; dirty_y=(y); dirty_x=(x); dirty_length=(len); dirty_offset=(off); } while(0)
#include "vga_text_exact.h"
static int text_damage(void) {
    USHORT cells[12][4], copy[12];
    int first,last,i;
    memset(cells,0xa5,sizeof(cells));
    for(i=0;i<12;++i) copy[i]=cells[i][0]=(USHORT)(0x4100+i);
    copy[5]=copy[11]=0; /* Pitch padding must be ignored. */
    CHECK(ega_text_find_dirty_lines((byte *)copy,(byte *)cells,3,5,44)==0);
    for(first=0;first<5;++first) for(last=first;last<5;++last) {
        copy[6+first]^=0x100;
        copy[6+last]^=1;
        records=0;
        CHECK(ega_text_find_dirty_lines((byte *)copy,(byte *)cells,3,5,44)==1);
        CHECK(dirty_y==64 && dirty_x==first*4 && dirty_offset==68);
        CHECK(dirty_length==2*(last-first+1));
        copy[6+first]^=0x100;
        copy[6+last]^=1;
    }
    return 0;
}
int main(void) {
    if(text_damage())return 1;
    update_alg.mark_byte=update_alg.mark_word=update_alg.mark_fill=original_callback;
    update_alg.mark_wfill=update_alg.mark_string=original_callback;
    update_alg.calc_update=update_alg.scroll_up=update_alg.scroll_down=original_callback;
    flag_mode_change_required();
    CHECK(pending && update_alg.mark_byte==simple_update && update_alg.mark_word==simple_update);
    CHECK(update_alg.mark_fill==simple_update && update_alg.mark_wfill==simple_update && update_alg.mark_string==simple_update);
    CHECK(update_alg.scroll_up==dummy_scroll && update_alg.scroll_down==dummy_scroll);
    CHECK(update_alg.calc_update==original_callback);
    /* Same geometry cannot imply unchanged callback state after invalidation. */
    pending=0; reset_paint_routines();
    CHECK(pending && update_alg.calc_update==dummy_calc);
    CHECK(update_alg.scroll_up==dummy_scroll && update_alg.scroll_down==dummy_scroll);
    reset_input(); if(application(80,0,1,0,1,3))return 1;
    reset_input(); input.chain4=1; if(application(320,0,1,0,1,3))return 1;
    reset_input(); EGA_CPU.chain=CHAIN2; if(application(160,0,1,0,1,3))return 1;
    reset_input(); input.colour256=1;input.seq4=1; if(application(320,99,0,0,1,3))return 1;
    /* A 256-colour plane still has 64 KiB when odd/even CPU votes remain set. */
    reset_input(); input.colour256=1;EGA_CPU.chain=CHAIN2;input.start=63000;
    if(application(80,1,1,0,1,3))return 1;
    reset_input(); input.colour256=1;EGA_CPU.chain=CHAIN2;input.start=65536-input.length;
    if(application(80,0,1,0,1,3))return 1;
    reset_input(); input.seq=1; if(application(80,99,0,0,1,3))return 1;
    reset_input(); input.start=64000; if(application(80,1,1,0,1,3))return 1;
    reset_input(); input.split=200;input.pixel=1;input.index=1; if(application(80,0,1,1,0,5))return 1;
    reset_input(); input.cga=1;input.length=0x4001; if(application(80,0,1,0,1,7))return 1;
    printf("VGA_APPLICATION_PASS checks=%u invalidation_entries=2 mode_cases=10 geometry_height=400 original_bodies=4 chain2_spans=15 downstream_stubs=1\n",checks);
    return 0;
}
