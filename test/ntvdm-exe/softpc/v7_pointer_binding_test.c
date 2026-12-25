#include <windows.h>
#include <stdio.h>

static unsigned char ntvdm_exe_test_planes[0x80000];
unsigned char *EGA_planes = ntvdm_exe_test_planes;
void (*paint_v7ptr)();
void (*clear_v7ptr)();
static const BYTE *ntvdm_exe_test_last_pattern;
static unsigned ntvdm_exe_test_last_x, ntvdm_exe_test_last_y, ntvdm_exe_test_calls;
static BOOL ntvdm_exe_test_last_paint;

void compat_console_graphics_v7_pointer(const BYTE *pattern, unsigned x,
                                       unsigned y, BOOL paint)
{
    ntvdm_exe_test_last_pattern=pattern; ntvdm_exe_test_last_x=x; ntvdm_exe_test_last_y=y; ntvdm_exe_test_last_paint=paint; ++ntvdm_exe_test_calls;
}

void ntvdm_exe_mvdm_softpc_v7_pointer_attach(void);

int main(void)
{
    ntvdm_exe_mvdm_softpc_v7_pointer_attach();
    if (!paint_v7ptr || !clear_v7ptr) return 1;
    paint_v7ptr(0x7ff00ul, 11, 17);
    if (ntvdm_exe_test_calls != 1 || ntvdm_exe_test_last_pattern != ntvdm_exe_test_planes + 0x7ff00 || !ntvdm_exe_test_last_paint ||
        ntvdm_exe_test_last_x != 11 || ntvdm_exe_test_last_y != 17) return 2;
    paint_v7ptr(0x7ff01ul, 0, 0);
    if (ntvdm_exe_test_calls != 1) return 3;
    EGA_planes = NULL;
    paint_v7ptr(0ul, 0, 0);
    if (ntvdm_exe_test_calls != 1) return 4;
    clear_v7ptr(11, 17);
    if (ntvdm_exe_test_calls != 2 || ntvdm_exe_test_last_pattern != NULL || ntvdm_exe_test_last_paint) return 5;
    puts("PASS original V7 pointer ABI, plane boundary and callback binding");
    return 0;
}
