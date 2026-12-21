#include <windows.h>
typedef WORD (WINAPI *guest_shell_callback)(LPSTR, WORD, LPSTR);
typedef DWORD (WINAPI *native_shell_callback)(LPSTR, WORD, LPSTR);
DECLSPEC_IMPORT HINSTANCE WINAPI WOWShellExecute(HWND,LPCSTR,LPCSTR,LPSTR,LPCSTR,INT,native_shell_callback);

static __declspec(thread) guest_shell_callback current_callback;
static DWORD WINAPI dispatch_shell(LPSTR command, WORD show, LPSTR directory)
{
    return current_callback(command, show, directory);
}

HINSTANCE WINAPI wow_shell_execute(HWND window,LPCSTR action,LPCSTR file,LPSTR parameters,
                                    LPCSTR directory,INT show,guest_shell_callback callback)
{
    guest_shell_callback outer = current_callback;
    current_callback = callback;
    __try {
        return WOWShellExecute(window, action, file, parameters, directory, show,
                               callback ? dispatch_shell : NULL);
    } __finally {
        current_callback = outer;
    }
}
