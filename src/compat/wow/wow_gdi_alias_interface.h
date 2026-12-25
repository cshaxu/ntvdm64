#pragma once
#include <windows.h>
enum { COMPAT_WOW_GDI_SYSTEM_COLOR_END=COLOR_MENUBAR+1 };
HANDLE __cdecl mvdm_wow_gdi_handle_to_native(WORD);
WORD __cdecl mvdm_wow_gdi_handle_from_native(HANDLE);
void __cdecl mvdm_wow_gdi_handle_retire(WORD);
BOOL __cdecl mvdm_wow_gdi_delete_object(HGDIOBJ);
BOOL __cdecl mvdm_wow_gdi_delete_dc(HDC);
HMETAFILE __cdecl mvdm_wow_gdi_close_metafile(HDC);
