#include <windows.h>
#include "compat/include/console_graphics.h"
#include "v7_selected_plane.h"
extern BYTE *EGA_planes;
extern void (*paint_v7ptr)(), (*clear_v7ptr)();

static void ntvdm_exe_show_v7(ULONG start, USHORT x, USHORT y)
{
    if (EGA_planes && start <= 4u * EGA_PLANE_SIZE - 256u)
        compat_console_graphics_v7_pointer(EGA_planes + start, x, y, TRUE);
}
static void ntvdm_exe_hide_v7(USHORT x, USHORT y)
{
    (void)x; (void)y;
    compat_console_graphics_v7_pointer(NULL, 0, 0, FALSE);
}
void ntvdm_exe_mvdm_softpc_v7_pointer_attach(void)
{
    clear_v7ptr = ntvdm_exe_hide_v7;
    paint_v7ptr = ntvdm_exe_show_v7;
}
