#include <windows.h>
typedef WORD (WINAPI *compat_wow_shell16)(PSTR,WORD,PSTR);
DECLSPEC_IMPORT HINSTANCE WINAPI WOWShellExecute(HWND,PCSTR,PCSTR,PSTR,PCSTR,int,
                                                DWORD (WINAPI *)(PSTR,WORD,PSTR));
static __declspec(thread) compat_wow_shell16 compat_wow_execute16;
static DWORD WINAPI compat_wow_widen(PSTR text, WORD mode, PSTR cwd) {
    return compat_wow_execute16(text, mode, cwd);
}
HINSTANCE WINAPI compat_wow_shell_execute(HWND owner, PCSTR verb, PCSTR target, PSTR args,
                                   PCSTR cwd, int mode, compat_wow_shell16 proc) {
    compat_wow_shell16 saved = compat_wow_execute16;
    __try {
        compat_wow_execute16 = proc;
        return WOWShellExecute(owner, verb, target, args, cwd, mode, proc ? compat_wow_widen : NULL);
    } __finally { compat_wow_execute16 = saved; }
}
