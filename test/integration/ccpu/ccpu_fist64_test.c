/* Real CCPU FLD/FISTP: four rounding modes, signed fractions and integers. */
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include <windows.h>
#include <float.h>
#include <xmmintrin.h>
#include "../../../src/mvdm-host/softpc.new/base/ccpu386/fpu.c"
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

/* Exercise the two private result paths without a product test export. */
static unsigned check_status(int intel, unsigned mask, unsigned rounding)
{
    NpxControl = (IU16)mask;
    npxRounding = (IU16)(rounding << 10);
    NpxStatus = 0;
    NpxException = NpxIntrNeeded = FALSE;
    if (intel) CheckOUPForIntel();
    else PostCheckOUP();
    return NpxStatus | ((unsigned)!!NpxException << 16) |
           ((unsigned)!!NpxIntrNeeded << 17);
}

static unsigned check_x87_results(void)
{
    static const unsigned sticky[] = {0, 8, 16, 32, 40, 48};
    static const double inputs[] = {1.0, 1e200, 1e-200, 1.0 / 3.0};
    static const unsigned stored[] = {0, 40, 48, 32};
    unsigned saved = _mm_getcsr(), failures = 0;
    _clearfp();
    for (unsigned i = 0; i < 6; ++i)
    for (unsigned mask = 0; mask < 64; mask += 8)
    for (unsigned rounding = 0; rounding < 4; ++rounding)
    for (int intel = 0; intel < 2; ++intel) {
        unsigned bits = sticky[i], pending = bits & ~mask;
        unsigned expected = bits | ((bits & 32) && rounding == 2 ? 512 : 0) |
            (pending ? 128 : 0) | (intel && (pending & 24) ? 1u << 17 :
                                  pending ? 1u << 16 : 0);
        _mm_setcsr((saved & ~63u) | 0x1f80 | bits);
        unsigned before = _statusfp();
        unsigned actual = check_status(intel, mask, rounding);
        if (actual != expected || _statusfp() != before) {
            fprintf(stderr, "x87 bits=%u mask=%u rounding=%u intel=%d actual=%x expected=%x\n",
                    bits, mask, rounding, intel, actual, expected);
            ++failures;
        }
    }
    for (unsigned i = 0; i < 4; ++i) {
        double value = inputs[i];
        float result;
        _clearfp();
        __asm { fld qword ptr [value] }
        __asm { fstp dword ptr [result] }
        unsigned before = _statusfp();
        if (check_status(0, 63, 0) != stored[i] ||
            check_status(1, 63, 0) != stored[i] || _statusfp() != before)
            ++failures;
    }
    _clearfp();
    _mm_setcsr(saved);
    fprintf(stderr, "X87 flags=384 stores=4 failures=%u\n", failures);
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
    session owner;
    static const unsigned char code[] = {
        0xdb,0xe3,0xd9,0x2e,0x00,0x11,0xdd,0x06,0x00,0x12,
        0xdf,0x3e,0x00,0x13,0xd6,0xfe
    };
    static const double values[] = {2.75,-2.75,2.0,-2.0};
    static const long expected[4][4]={{3,-3,2,-2},{2,-3,2,-2},{3,-2,2,-2},{2,-2,2,-2}};
    unsigned mode,v,i,failures=0;
    session_initialize(&owner,45);
    if (!session_activate(&owner)||!session_thread_bind(&owner)) return 2;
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
