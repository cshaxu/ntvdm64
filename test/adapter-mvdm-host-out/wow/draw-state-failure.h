#include <windows.h>
HDC WINAPI draw_state_create_dc(HDC);
#define CreateCompatibleDC draw_state_create_dc
