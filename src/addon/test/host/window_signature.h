#pragma once
#include <windows.h>
#include <stdio.h>

/* Keep localized class and caption identity independent of the pipe code page. */
static void window_signature(HWND window, const WCHAR *kind, const WCHAR *text)
{
    printf("window-utf16=%p visible=%d class=", window, IsWindowVisible(window));
    for (; *kind; ++kind) printf("%04X", (unsigned)*kind);
    printf(" text=");
    for (; *text; ++text) printf("%04X", (unsigned)*text);
    printf("\n");
}
