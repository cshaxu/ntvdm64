#include <windows.h>
HDC WINAPI draw_state_create_dc(HDC);
#define CreateCompatibleDC draw_state_create_dc
HGDIOBJ WINAPI draw_state_select_object(HDC, HGDIOBJ);
#define SelectObject draw_state_select_object
