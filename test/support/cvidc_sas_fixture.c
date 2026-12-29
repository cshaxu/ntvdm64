/* CCPU-profile setup for the C-VID fixture's real SAS execution checks. */
#include "insignia.h"
#include "host_def.h"
#include "sas.h"
#include "gmi.h"
#include "ntvdm-exe/session/session.h"
extern void sas_init(PHY_ADDR), sas_term(void), c_cpu_init(void);
extern MEM_HANDLERS Glue_writes;
static ntvdm_exe_session owner;
int cvidc_sas_fixture_begin(void)
{
    ntvdm_exe_session_initialize(&owner, 1);
    if (!ntvdm_exe_session_activate(&owner) || !ntvdm_exe_session_thread_bind(&owner)) return 0;
    sas_init(0x200000);
    if (!ntvdm_exe_session_guest_memory_begin(&owner)) return 0;
    c_cpu_init();
    gmi_define_mem(VIDEO, &Glue_writes);
    c_sas_connect_memory(0xa0000, 0xbffff, SAS_VIDEO);
    return 1;
}
void cvidc_sas_fixture_end(void)
{
    ntvdm_exe_session_guest_memory_end(&owner);
    sas_term();
}

#include <stdio.h>
#include <string.h>
#include "egacpu.h"
#include "egaports.h"
#include "cpu_vid.h"
#include "gfx_upd.h"
#include CpuH
#include "video.h"
#include "xt.h"
#include "config.h"
#include "gvi.h"
#include "egagraph.h"
#include "vgaports.h"
#include "egamode.h"
extern void ega_mode2_chn_b_write(ULONG, ULONG);
static unsigned legacy_marks;
static boolean legacy_mark(int offset) { (void)offset; ++legacy_marks; return TRUE; }
int cvidc_bios_store_checks(IU8 *planes)
{
    unsigned mode, odd, n, mask, i, j, errors = 0, cases = 0;
    IU8 expected[16];
    EGA_planes = planes;
    EGA_CPU.chain = CHAIN2;
    EGA_CPU.ram_enabled = 1;
    EGA_CPU.sr_enable = 0;
    setVideochain(CHAIN2);
    setVideorotate(0);
    sas_store(vd_video_mode, 3);
    sas_storew(VID_COLS, 80);
    sas_storew(VID_CURPOS + 2, 0);
    /* Text copy, general mode 0, latch copy, mode 2 direct and logical. */
    for (mode = 0; mode < 5; ++mode) {
        EGA_CPU.write_mode = mode < 2 ? 0 : mode == 2 ? 1 : 2;
        EGA_CPU.ega_state.mode_0.lookup = mode == 1;
        EGA_CPU.saved_mode_chain = 255;
        setVideowrstate(EGA_CPU.ega_state.mode_0.lookup);
        setVideoplane_enable((IU8)(mode == 0 ? 3 : 15));
        ega_write_routines_update(CHAINED);
        update_alg.mark_byte = legacy_mark;
        update_alg.mark_word = legacy_mark;
        EGA_CPU.fun_or_protection = mode == 4;
        setVideodata_and_mask(0xffffffffu);
        setVideodata_xor_mask(0);
        setVideolatch_xor_mask(0xffffffffu);
        setVideolatches(0x78563412u);
        for (mask = 1; mask <= (mode ? 8u : 1u); mask *= 2) {
            unsigned enabled = mode ? mask : 3;
            setVideoplane_enable((IU8)enabled);
            for (odd = 0; odd < 2; ++odd) for (n = 1; n <= 2; ++n) {
                unsigned value = odd ? 0x9f6f : 0x9255;
                memset(planes + 0x400, 0xa5, sizeof(expected));
                memset(expected, 0xa5, sizeof(expected));
                /* Two adjacent guest bytes share a cell. Successive cell bases are eight bytes apart. */
                for (i = 0; i < n; ++i) for (j = 0; j < 4; ++j) {
                    unsigned a = odd + i, v = (value >> (8*i)) & 255;
                    if ((a & 1) != (j & 1) || !(enabled & (1u << j))) continue;
                    expected[(a/2)*8+j] = (IU8)(mode < 2 ? v : mode == 2 ?
                        0x12 + j*0x22 : ((v >> j) & 1) ? 255 : 0);
                }
                sas_storew(VID_LEN, (IU16)(0x100 + odd));
                setBH(1);
                setCX(1);
                setAL((IU8)value);
                setBL((IU8)(value >> 8));
                if (n == 1) vd_write_char();
                else vd_write_char_attrib();
                ++cases;
                if (memcmp(expected, planes + 0x400, sizeof(expected))) {
                    fprintf(stderr, "BIOS mode=%u mask=%u odd=%u bytes=%u\n", mode, enabled, odd, n);
                    ++errors;
                }
            }
        }
    }
    fprintf(stderr, "BIOS_CHAIN2 cases=%u failures=%u\n", cases, errors);
    return errors != 0;
}

int cvidc_legacy_plane_enable(IU8 *planes)
{
    IU8 *saved = EGA_planes;
    ULONG protection = EGA_CPU.fun_or_protection;
    IU8 enable = getVideoplane_enable();
    T_mark_byte mark = update_alg.mark_byte;
    unsigned parity, plane, i, failures = 0;
    EGA_planes = planes; EGA_CPU.fun_or_protection = 0;
    update_alg.mark_byte = legacy_mark; legacy_marks = 0;
    for (parity = 0; parity < 2; ++parity)
    for (plane = 0; plane < 4; ++plane) {
        memset(planes + 0x400, 0xa5, 4);
        setVideoplane_enable((IU8)(1u << plane));
        ega_mode2_chn_b_write(15, 0x100 + parity);
        for (i = 0; i < 4; ++i) {
            IU8 expected = i == plane && (i & 1u) == parity ? 0xff : 0xa5;
            if (planes[0x400 + i] != expected) ++failures;
        }
    }
    EGA_planes = saved; EGA_CPU.fun_or_protection = protection;
    setVideoplane_enable(enable); update_alg.mark_byte = mark;
    fprintf(stderr, "LEGACY_PLANE_ENABLE cases=8 failures=%u marks=%u\n", failures, legacy_marks);
    return failures || legacy_marks != 8;
}

int cvidc_bios_pixel_checks(IU8 *planes)
{
    unsigned mode, row, x, op, failed = 0, cases = 0;
    IU8 saved = video_adapter;
    video_adapter = VGA;
    EGA_planes = planes;
    update_alg.mark_byte = legacy_mark;
    for (mode = 4; mode <= 5; ++mode) {
        sas_store(vd_video_mode, (IU8)mode);
        for (row = 0; row < 4; ++row) for (x = 8; x < 16; ++x) for (op = 0; op < 2; ++op) {
            unsigned addr = (row & 1) * 8192 + (row / 2) * 80 + x / 4;
            unsigned index = (addr / 2) * 8 + (addr & 1);
            unsigned shift = (3 - x % 4) * 2;
            unsigned old = 0x55, colour = 3u << shift;
            unsigned expected = op ? old ^ colour : old | colour;
            planes[index] = (IU8)old;
            setCX((IU16)x);
            setDX((IU16)row);
            setAL((IU8)(op ? 0x83 : 3));
            vd_write_dot();
            ++cases;
            if (planes[index] != expected) ++failed;
        }
    }
    video_adapter = saved;
    fprintf(stderr, "BIOS_PIXEL cases=%u failures=%u\n", cases, failed);
    return failed != 0;
}
extern void do_new_cursor(void);
static void cursor_notify(int a, int b) { (void)a; (void)b; }
int cvidc_cursor_checks(void)
{
    IU8 adapter = video_adapter;
    VIDEOFUNCS callbacks = {0}, *saved = working_video_funcs;
    int h, start, end, off, row;
    unsigned errors = 0, count = 0;
    callbacks.cursor_size_changed = cursor_notify;
    working_video_funcs = &callbacks;
    video_adapter = VGA;
    set_cur_y(0);
    set_screen_height(399);
    /* Only valid end scan lines. The XP off-cell block fallback is a separate question. */
    for (h = 1; h <= 32; ++h) {
        set_char_height(h);
        for (start = 0; start < 32; ++start) for (end = 0; end < h; ++end)
        for (off = 0; off <= 1; ++off) {
            crt_controller.cursor_start.as.abyte = (IU8)(start | (off << 5));
            crt_controller.cursor_end.as.abyte = (IU8)end;
            do_new_cursor();
            ++count;
            for (row = 0; row < h; ++row) {
                int expected = !off && row >= start && row <= end;
                int actual = is_cursor_visible() &&
                    ((row >= get_cursor_start() && row < get_cursor_start() + get_cursor_height()) ||
                     (row >= get_cursor_start1() && row < get_cursor_start1() + get_cursor_height1()));
                if (expected != actual) {
                    ++errors;
                    break;
                }
            }
        }
    }
    video_adapter = adapter;
    working_video_funcs = saved;
    fprintf(stderr, "CURSOR cases=%u errors=%u\n", count, errors);
    return errors != 0;
}
extern void vga_seq_mem_mode(io_addr, half_word);
extern void vga_gc_mode(io_addr, half_word);
extern void vga_crtc_outb(io_addr, half_word);
extern void vga_ipstat1_inb(io_addr, half_word *);
/* Drive the linked port handler without timing a busy loop on the host. */
static ULONG scan_tick;
ULONG GetPerfCounter(void) { return scan_tick; }
static unsigned check_status_port(void)
{
    static const struct { unsigned tick, text, graphics; } samples[] = {
        {0,5,5}, {24,5,5}, {25,4,5}, {25,4,5}, {25,5,5},
        {26,4,4}, {26,4,4}, {26,5,4}, {100,5,5}, {124,5,5},
        {125,13,13}, {135,13,13}, {136,5,5}
    };
    unsigned i, errors = 0;
    half_word status;
    for (i = 0; i < sizeof(samples)/sizeof(samples[0]); ++i) {
        scan_tick = 1000 + samples[i].tick;
        EGA_GRAPH.display_state.as_byte = 0x80;
        vga_ipstat1_inb(0x3da, &status);
        if (status != samples[i].text) ++errors;
        EGA_GRAPH.display_state.as_byte = 0;
        vga_ipstat1_inb(0x3da, &status);
        if (status != samples[i].graphics) ++errors;
    }
    return errors;
}
static void quiet_fonts(void) {}
static DISPLAY_MODE paint_mode;
static void capture_paint(DISPLAY_MODE mode, int height) { (void)height; paint_mode = mode; }
int cvidc_vga_select_checks(void)
{
    VIDEOFUNCS video = {0}, *saved = working_video_funcs;
    IU8 adapter = video_adapter;
    unsigned edge, errors = check_status_port();
    video.update_fonts = quiet_fonts;
    video.set_paint = capture_paint;
    working_video_funcs = &video;
    video_adapter = VGA;
    EGA_GRAPH.display_state.as_byte = 0;
    EGA_GRAPH.multiply_vert_by_two = 0;
    set_screen_height(399);
    set_char_height(2);
    set_pc_pix_height(1);
    set_screen_split(1023);
    /* SR4 and GC5 choose odd/even CPU access with planar 256-colour scanout. */
    vga_seq_mem_mode(0x3c5, 2);
    vga_gc_mode(0x3cf, 0x50);
    vga_crtc_outb(0x3d4, 0x13);
    vga_crtc_outb(0x3d5, 40);
    for (edge = 0; edge < 2; ++edge) {
        set_screen_start(49536 + edge);
        choose_vga_display_mode();
        if (EGA_CPU.chain != CHAIN2 || get_munged_index() != edge || get_memory_chained() || get_offset_per_line() != 80 ||
            get_screen_length() != 16000 || !!get_screen_can_wrap() != edge ||
            paint_mode != (edge ? EGA_HI_WR : EGA_HI)) ++errors;
    }
    /* Leave 256 colours without changing the CPU chain. */
    vga_gc_mode(0x3cf, 0x10);
    choose_vga_display_mode();
    if (!get_memory_chained() || get_offset_per_line() != 160) ++errors;
    working_video_funcs = saved;
    video_adapter = adapter;
    fprintf(stderr,"VGA_SCANOUT errors=%u\n",errors);
    return errors != 0;
}

extern void vga_extn_outb(io_addr, half_word);
extern void draw_v7ptr(void);
static unsigned pointer_x, pointer_y;
static void capture_pointer(sys_addr pattern, word x, word y)
{
    (void)pattern;
    pointer_x = x;
    pointer_y = y;
}

int cvidc_v7_pointer_checks(void)
{
    unsigned seq, chain, colour, x, failures = 0;
    void (*saved)() = paint_v7ptr;
    paint_v7ptr = capture_pointer;
    extensions_controller.cursor_attrs.as_bfld.pointer_enable = 1;
    extensions_controller.ptr_vert_posn_lo = 6;
    for (seq = 0; seq < 2; ++seq)
    for (chain = 0; chain < 2; ++chain)
    for (colour = 0; colour < 2; ++colour) {
        sequencer.address.as.abyte = 0xfc;
        vga_extn_outb(0x3c5, (IU8)(seq ? 0x20 : 0));
        vga_seq_mem_mode(0x3c5, (IU8)(chain ? 14 : 6));
        vga_gc_mode(0x3cf, (IU8)(colour ? 0x40 : 0));
        if (!!get_chain4_mode() != chain || !!get_seq_chain4_mode() != seq ||
            !!get_256_colour_mode() != colour) ++failures;
        for (x = 16; x < 18; ++x) {
            pointer_x = pointer_y = 0;
            extensions_controller.ptr_horiz_posn_lo = (IU8)x;
            draw_v7ptr();
            if (pointer_x != (seq && colour ? x/2 : x) || pointer_y != 6) ++failures;
        }
    }
    extensions_controller.cursor_attrs.as_bfld.pointer_enable = 0;
    paint_v7ptr = saved;
    fprintf(stderr, "V7_POINTER cases=16 failures=%u\n", failures);
    return failures != 0;
}

#include "ios.h"
extern void vga_gc_mask(io_addr, half_word), vga_gc_mask_ff(io_addr, half_word);
extern void ega_gc_mask_ff(io_addr, half_word);
extern void (*ega_gc_regs[])(io_addr, half_word);
static void ignore_font(int index) { (void)index; }

int cvidc_gc8_ports(void)
{
    VIDEOFUNCS video = {0}, *saved = working_video_funcs;
    unsigned round, m, failures = 0;
    video.free_font = ignore_font;
    working_video_funcs = &video;
    video_adapter = VGA;
    io_init();
    for (round = 0; round < 2; ++round) {
        vga_init();
        if (ega_gc_regs[8] != vga_gc_mask_ff) ++failures;
        for (m = 0; m < 256; ++m) {
            if (round) outw(EGA_GC_INDEX, (IU16)((m << 8) | 8));
            else {
                outb(EGA_GC_INDEX, 8);
                outb(EGA_GC_DATA, (IU8)m);
            }
            if (getVideobit_prot_mask() != m * 0x01010101u ||
                ega_gc_regs[8] != (m == 255 ? vga_gc_mask_ff : vga_gc_mask)) ++failures;
        }
        /* INT 10h/1Ch restores the nine GC registers in index order. */
        for (m = 0; m < 9; ++m) {
            outb(EGA_GC_INDEX, (IU8)m);
            outb(EGA_GC_DATA, (IU8)(m == 8 ? 0x55 : 0));
        }
        if (getVideobit_prot_mask() != 0x55555555u || ega_gc_regs[8] != vga_gc_mask) ++failures;
        outw(EGA_GC_INDEX, 0xff08);
        if (getVideobit_prot_mask() != 0xffffffffu || ega_gc_regs[8] != vga_gc_mask_ff) ++failures;
        vga_term();
        /* The EGA table is visible again only with the ports disconnected. */
        if (ega_gc_regs[8] != ega_gc_mask_ff) ++failures;
        outb(EGA_GC_INDEX, 8);
        outb(EGA_GC_DATA, 0x45);
        outw(EGA_GC_INDEX, 0x2708);
        if (getVideobit_prot_mask() != 0xffffffffu) ++failures;
    }
    working_video_funcs = saved;
    fprintf(stderr, "VGA_GC8 ports=512 cycles=2 failures=%u\n", failures);
    return failures != 0;
}

extern void remove_old_cursor(void);
extern LONG dirty_curs_x, dirty_curs_y, dirty_curs_offs;
static int cursor_calls, cursor_valid;

static void record_cursor(int offset, int x, int y, int width, int height)
{
    ++cursor_calls;
    cursor_valid = offset == 424 && x == 24 && y == 16 && width == 2 && height == 1;
}

int check_cursor_erase(void)
{
    void (*saved)() = paint_screen;
    PCDisplay.pc_pix_height = PCDisplay.host_pix_height = 1;
    PCDisplay.pix_char_width = PCDisplay.char_height = 8;
    dirty_curs_x = 3;
    dirty_curs_y = 2;
    dirty_curs_offs = 424;
    paint_screen = record_cursor;
    remove_old_cursor();
    remove_old_cursor();
    paint_screen = saved;
    if (cursor_calls != 1 || !cursor_valid) return 1;
    fprintf(stderr, "CURSOR_ERASE cells=1 height=1\n");
    return 0;
}
