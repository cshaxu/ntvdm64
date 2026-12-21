#include <windows.h>
BOOL WINAPI wow_get_class_info(HINSTANCE,LPCSTR,LPWNDCLASSA);
#undef GetClassInfo
#define GetClassInfo wow_get_class_info
