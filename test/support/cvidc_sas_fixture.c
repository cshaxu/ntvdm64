/* CCPU-profile setup for the C-VID fixture's real SAS execution checks. */
#include "insignia.h"
#include "host_def.h"
#include "sas.h"
#include "gmi.h"
#include "ntvdm-exe/session/session.h"
extern void sas_init(PHY_ADDR), sas_term(void), c_cpu_init(void);
extern int mvdm_softpc_guest_memory_begin(session *);
extern void mvdm_softpc_guest_memory_end(session *);
extern MEM_HANDLERS Glue_writes;
static session owner;
int cvidc_sas_fixture_begin(void)
{
    session_initialize(&owner, 1);
    if (!session_activate(&owner) || !session_thread_bind(&owner)) return 0;
    sas_init(0x200000);
    if (!mvdm_softpc_guest_memory_begin(&owner)) return 0;
    c_cpu_init();
    gmi_define_mem(VIDEO, &Glue_writes);
    c_sas_connect_memory(0xa0000, 0xbffff, SAS_VIDEO);
    return 1;
}
void cvidc_sas_fixture_end(void)
{
    mvdm_softpc_guest_memory_end(&owner);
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
