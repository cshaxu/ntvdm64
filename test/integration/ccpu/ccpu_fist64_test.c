/* Guest arithmetic and x87 status handling under all four rounding modes. */
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include <windows.h>
#include <float.h>
#include <xmmintrin.h>
/* Count requests before the real dispatcher folds them into one pending bit. */
#define DoNpxException counted_npx_exception
#include "../../../src/mvdm-host/softpc.new/base/ccpu386/fpu.c"
#undef DoNpxException
#include <xt.h>
#include <sas.h>
#include "ntvdm-exe/session/session.h"

extern void sas_init(PHY_ADDR), c_cpu_init(void), phy_w32(IU32, IU32);
extern IU32 phy_r32(PHY_ADDR);
extern void host_simulate(void), c_setIP(IU16);
extern ISM32 c_setCS(IU16), c_setDS(IU16);
static jmp_buf boundary;
static int vector;
extern IBOOL NpxIntrNeeded;
extern void DoNpxException(void);
static unsigned deliveries;

void counted_npx_exception(void)
{
    ++deliveries;
    DoNpxException();
}

/* Exercise the two private result paths without a product test export. */
static int check_status(int intel, unsigned mask, unsigned rounding,
                        unsigned bits, int pending, unsigned initial)
{
    /* Independent three-query reference. Overflow takes precedence when
       the host already has both range flags set. */
    unsigned before = _statusfp();
    unsigned mxcsr = _mm_getcsr();
    unsigned observed = (HostGetOverflowException() ? 8u : 0) |
                        (HostGetUnderflowException() ? 16u : 0) |
                        (HostGetPrecisionException() ? 32u : 0);
    unsigned raised = (observed & 8) ? observed & ~16u : observed;
    unsigned unmasked = raised & ~mask;
    unsigned deliver = intel && (unmasked & (8 | 16));
    unsigned expected = initial | raised | (unmasked ? 0x80 : 0);
    if (raised & 32)
        expected = (expected & ~0x200u) | (rounding == 2 ? 0x200 : 0);

    NpxControl = (IU16)mask;
    npxRounding = (IU16)(rounding << 10);
    NpxStatus = initial;
    NpxException = pending;
    NpxIntrNeeded = FALSE;
    tag_or = 0x55;
    deliveries = 0;
    if (intel) CheckOUPForIntel();
    else PostCheckOUP();
    unsigned control;
    if (observed == bits && NpxStatus == expected &&
        !!NpxException == (!deliver && (pending || unmasked)) &&
        tag_or == (intel ? deliver : 0x55) && deliveries == deliver &&
        !!NpxIntrNeeded == (deliver != 0) && _statusfp() == before &&
        npxRounding == (rounding << 10) &&
        !_controlfp_s(&control, 0, 0) && (control & _MCW_RC) == (rounding << 8) &&
        _mm_getcsr() == mxcsr && (mxcsr & _MM_ROUND_MASK) == (rounding << 13))
        return 0;
    fprintf(stderr, "x87 intel=%d bits=%u mask=%u round=%u pending=%d initial=%x "
            "status=%lx expected=%x tag=%x deliveries=%u\n",
            intel, bits, mask, rounding, pending, initial, NpxStatus,
            expected, tag_or, deliveries);
    return 1;
}

static unsigned check_x87_results(void)
{
    static const double inputs[] = {1.0, 1e200, 1e-200, 1.0 / 3.0};
    static const unsigned stored[] = {0, 40, 48, 32};
    unsigned saved = _mm_getcsr(), saved_control, control;
    unsigned failures = 0, cases = 0;
    if (_controlfp_s(&saved_control, 0, 0)) return 1;
    _clearfp();
    for (unsigned rounding = 0; rounding < 4; ++rounding) {
        if (_controlfp_s(&control, rounding << 8, _MCW_RC)) ++failures;
        unsigned base = (_mm_getcsr() & ~63u) | _MM_MASK_MASK;
        for (unsigned bits = 0; bits < 64; bits += 8)
        for (unsigned mask = 0; mask < 64; mask += 8)
        for (int pending = 0; pending < 2; ++pending)
        for (int seeded = 0; seeded < 2; ++seeded)
        for (int intel = 0; intel < 2; ++intel) {
            _mm_setcsr(base | bits);
            /* Seed C3, C1, C0 and invalid to check preservation and C1 reset. */
            failures += check_status(intel, mask, rounding, bits, pending,
                                     seeded ? 0x4301 : 0);
            ++cases;
        }
    }
    if (_controlfp_s(&control, _RC_NEAR, _MCW_RC)) ++failures;
    for (unsigned i = 0; i < 4; ++i) {
        double value = inputs[i];
        float result;
        _clearfp();
        __asm { fld qword ptr [value] }
        __asm { fstp dword ptr [result] }
        for (int intel = 0; intel < 2; ++intel)
            failures += check_status(intel, 63, 0, stored[i], 0, 0);
    }
    _clearfp();
    if (_controlfp_s(&control, saved_control & _MCW_RC, _MCW_RC)) ++failures;
    _mm_setcsr(saved);
    fprintf(stderr, "X87 flags=%u stores=4 failures=%u\n", cases, failures);
    return failures;
}
BOOL host_exint_hook(IS32 number, IS32 error)
{
    (void)error;
    vector = number;
    longjmp(boundary, 1);
}

int main(void)
{
    ntvdm_exe_session owner;
    static const unsigned char code[] = {
        0xdb,0xe3,0xd9,0x2e,0x00,0x11,0xdd,0x06,0x00,0x12,
        0xdf,0x3e,0x00,0x13,0xd6,0xfe
    };
    static const double values[] = {2.75,-2.75,2.0,-2.0};
    static const long expected[4][4]={{3,-3,2,-2},{2,-3,2,-2},{3,-2,2,-2},{2,-2,2,-2}};
    unsigned mode,v,i,failures=0;
    ntvdm_exe_session_initialize(&owner,45);
    if (!ntvdm_exe_session_activate(&owner)||!ntvdm_exe_session_thread_bind(&owner)) return 2;
    sas_init(0x200000);c_cpu_init();
    for(mode=0;mode<4;++mode) for(v=0;v<4;++v){
        IU32 words[2],lo,hi;
        memcpy(words,&values[v],8);
        phy_w32(0x1100,0x037f|(mode<<10));
        phy_w32(0x1200,words[0]);phy_w32(0x1204,words[1]);
        phy_w32(0x1300,0xcccccccc);phy_w32(0x1304,0xcccccccc);
        for(i=0;i<sizeof(code);++i)c_sas_store(0x8000+i,code[i]);
        (void)c_setCS(0);(void)c_setDS(0);c_setIP(0x8000);vector=-1;
        if(!setjmp(boundary))host_simulate();
        lo=phy_r32(0x1300);hi=phy_r32(0x1304);
        if(vector!=-1||lo!=(IU32)expected[mode][v]||hi!=(expected[mode][v]<0?0xffffffffu:0)){
            ++failures;fprintf(stderr,"FAIL mode=%u value=%g vector=%d result=%08lx:%08lx expected=%ld\n",mode,values[v],vector,hi,lo,expected[mode][v]);
        }
    }
    fprintf(stderr,"FIST64 cases=16 failures=%u\n",failures);
    /* FNINIT, FLDZ, MOV CX,50000, FADD m32, FST m32, LOOP, FSTP m32, BOP. */
    static const unsigned char arithmetic[] = {
        0xdb,0xe3,0xd9,0xee,0xb9,0x50,0xc3,
        0xd8,0x06,0x00,0x12,0xd9,0x16,0x00,0x13,0xe2,0xf6,
        0xd9,0x1e,0x00,0x14,0xd6,0xfe
    };
    for (i = 0; i < sizeof(arithmetic); ++i)
        c_sas_store(0x8000 + i, arithmetic[i]);
    phy_w32(0x1200, 0x3f800000); /* 1.0f */
    c_setIP(0x8000);
    vector = -1;
    if (!setjmp(boundary)) host_simulate();
    if (vector != -1 || phy_r32(0x1300) != 0x47435000 ||
        phy_r32(0x1400) != 0x47435000) {
        fprintf(stderr, "x87 expected 50000.0f, vector=%d stores=%lx/%lx\n",
                vector, phy_r32(0x1300), phy_r32(0x1400));
        ++failures;
    }
    failures += check_x87_results();
    return failures?1:0;
}
