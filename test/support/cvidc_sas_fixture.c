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
extern void ega_mode2_chn_b_write(ULONG, ULONG);
static unsigned legacy_marks;
static boolean legacy_mark(int offset) { (void)offset; ++legacy_marks; return TRUE; }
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
