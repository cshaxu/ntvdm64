#include <windows.h>
BOOL __stdcall wow_dialog_native_adjust_window_rect_ex(LPRECT rect,DWORD style,BOOL menu,DWORD exstyle) { return AdjustWindowRectEx(rect,style,menu,exstyle); }
