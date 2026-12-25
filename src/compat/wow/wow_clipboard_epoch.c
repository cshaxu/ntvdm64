#include <windows.h>
#include "compat/include/wow_clipboard_epoch.h"
void WINAPI wow_clipboard_opened(void (WINAPI *invalidate)(void)) {
    static DWORD seen;
    DWORD serial = GetClipboardSequenceNumber();
    if (serial != seen) {
        DWORD pid = 0;
        seen = serial;
        GetWindowThreadProcessId(GetClipboardOwner(), &pid);
        if (GetCurrentProcessId() != pid) invalidate();
    }
}
