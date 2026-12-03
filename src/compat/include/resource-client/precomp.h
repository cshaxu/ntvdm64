/* One compile environment for the retained resource and dialog algorithms. */
#include "control-client/precomp.h"
#include "non-mvdm/windows/core/w32inc/newres.h"
#include "wow_bitmap_bindings.h"
/* XP client/user32.def:571 exports this operation under its public W name. */
#define NtUserCreateAcceleratorTable CreateAcceleratorTableW
/* XP public/internal/windows/inc/winuserp.h:1282-1288. */
HWND WINAPI CreateDialogIndirectParamAorW(HANDLE, LPCDLGTEMPLATE, HWND,
    DLGPROC, LPARAM, UINT);
/* XP public/internal/windows/inc/winuserp.h:1443,1449. */
#define OCR_SIZEALL_DEFAULT 109
#define OCR_ICON_DEFAULT 115
#ifndef WOW_BITMAP_FIXTURE_BINDINGS
#include "wow_menu_resource_bindings.h"
#define WCSToMB(text, count, output, capacity, allocate) \
    WCSToMBEx(0, text, count, output, capacity, allocate)
#endif
