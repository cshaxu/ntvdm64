#ifndef WOW_CONTROL_DRAWING_PRECOMP_H
#define WOW_CONTROL_DRAWING_PRECOMP_H
#include "wow_control_brushes.h"
#include "wow_edit_native_bindings.h"
#include "non-mvdm/windows/core/w32inc/w32gdip.h"
#include "non-mvdm/public/internal/windows/inc/wingdip.h"
#include "wow_edit_entry_bindings.h"
#include "wow_user_client_view_layout.h"
typedef char wow_drawing_color_capacity[(sizeof(wow_edit_system_brushes) /
    sizeof(wow_edit_system_brushes[0]) == COLOR_MAX) ? 1 : -1];

/* OPENNT-HOST-077: resource/metric leaves only. Original DrawFrame retains
 * its geometry, raster operation, brush selection and return behavior. */
#define ahbrSystem wow_edit_system_brushes
#define ghbrGray wow_edit_gray_brush
#define SYSMET(index) GetSystemMetrics(SM_##index)
#define UserPolyPatBlt wow_edit_native_PolyPatBlt
#define UserAssert(condition) ((void)0)
/* XP rtl/draw.c retains its geometry; native USER/GDI own metrics/resources. */
#undef SYSMETRTL
#define SYSMETRTL(index) GetSystemMetrics(SM_##index)
#undef SYSRGBRTL
#define SYSRGBRTL(index) GetSysColor(COLOR_##index)
#undef SYSHBRUSH
#define SYSHBRUSH(index) wow_edit_system_brushes[index]
#endif
