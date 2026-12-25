#include <windows.h>
BOOL WINAPI compat_wow_get_class_info(HINSTANCE,LPCSTR,LPWNDCLASSA);
#undef GetClassInfo
#define GetClassInfo compat_wow_get_class_info
