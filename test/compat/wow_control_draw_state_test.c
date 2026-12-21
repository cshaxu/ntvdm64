#include <windows.h>
#include <stdio.h>

int main(void)
{
    HWND button = CreateWindowExW(0, L"BUTTON", L"Test", WS_POPUP | BS_AUTORADIOBUTTON,
                                 0, 0, 100, 24, NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!button) return 1;
    SendMessageW(button, BM_SETSTATE, TRUE, 0);
    if (SendMessageW(button, BM_GETSTATE, 0, 0) != BST_PUSHED) return 2;
    SendMessageW(button, BM_SETCHECK, BST_CHECKED, 0);
    if (SendMessageW(button, BM_GETSTATE, 0, 0) != (BST_PUSHED | BST_CHECKED)) return 3;
    SendMessageW(button, BM_SETSTATE, FALSE, 0);
    if (SendMessageW(button, BM_GETSTATE, 0, 0) != BST_CHECKED) return 3;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP image = CreateBitmap(100, 24, 1, 1, NULL);
    if (!dc || !image) return 4;
    HGDIOBJ previous = SelectObject(dc, image);
    if (!previous || previous == HGDI_ERROR) return 5;
    SendMessageW(button, WM_PRINTCLIENT, (WPARAM)dc, PRF_CLIENT);
    GdiFlush();
    DWORD baseline = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (int i = 0; i < 16; ++i) {
        SendMessageW(button, BM_SETCHECK, i & 1, 0);
        SendMessageW(button, WM_PRINTCLIENT, (WPARAM)dc, PRF_CLIENT);
        if (SendMessageW(button, BM_GETSTATE, 0, 0) != (i & 1)) return 6;
    }
    GdiFlush();
    if (GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) != baseline) return 6;
    if (SelectObject(dc, previous) != image || !DeleteObject(image) ||
        !DeleteDC(dc) || !DestroyWindow(button)) return 7;
    puts("WOW_CONTROL_DRAW_NATIVE state_preserved=1 handles_balanced=1");
    return 0;
}
