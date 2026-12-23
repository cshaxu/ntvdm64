#include <windows.h>
typedef WORD (WINAPI *Shell16)(PSTR,WORD,PSTR);
DECLSPEC_IMPORT HINSTANCE WINAPI WOWShellExecute(HWND,PCSTR,PCSTR,PSTR,PCSTR,int,
                                                DWORD (WINAPI *)(PSTR,WORD,PSTR));
static __declspec(thread) Shell16 execute16;
static DWORD WINAPI widen(PSTR text, WORD mode, PSTR cwd) {
    return execute16(text, mode, cwd);
}
HINSTANCE WINAPI wow_shell_execute(HWND owner, PCSTR verb, PCSTR target, PSTR args,
                                   PCSTR cwd, int mode, Shell16 proc) {
    Shell16 saved = execute16;
    __try {
        execute16 = proc;
        return WOWShellExecute(owner, verb, target, args, cwd, mode, proc ? widen : NULL);
    } __finally { execute16 = saved; }
}
