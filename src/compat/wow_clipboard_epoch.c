#include <windows.h>
#include "compat/include/wow_clipboard_epoch.h"

void WINAPI wow_clipboard_opened(void (WINAPI *clear)(void))
{
    static DWORD sequence;
    DWORD current = GetClipboardSequenceNumber(), owner = 0;
    if (sequence == current) return;
    sequence = current;
    GetWindowThreadProcessId(GetClipboardOwner(), &owner);
    if (owner != GetCurrentProcessId()) clear();
}
