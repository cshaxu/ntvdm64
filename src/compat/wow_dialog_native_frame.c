#include <windows.h>
BOOL __stdcall ResearchNativeAdjustWindowRectEx(LPRECT rect,DWORD style,BOOL menu,DWORD exstyle) { return AdjustWindowRectEx(rect,style,menu,exstyle); }
