#include <windows.h>
HDC WINAPI draw_state_create_dc(HDC);
#define CreateCompatibleDC draw_state_create_dc
HGDIOBJ WINAPI draw_state_select_object(HDC, HGDIOBJ);
#define SelectObject draw_state_select_object

HBITMAP WINAPI draw_state_create_bitmap(int, int, UINT, UINT, const void *);
#define CreateBitmap draw_state_create_bitmap
