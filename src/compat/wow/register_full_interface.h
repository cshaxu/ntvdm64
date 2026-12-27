
#include "creator_wait_interface.h"
#include "owner_interface.h"
#include "task_input_interface.h"
#include "wow_user_session_binding_interface.h"
LONG NTAPI RegisterWowExec(HWND);
static LONG NTAPI compat_wow_register_full(HWND w) {
    if(w && !(w=compat_wow_native_window(w)))return (LONG)0xc0000008;
    return RegisterWowExec(w);
}
#define RegisterWowExec(w) compat_wow_register_full(w)

/* A successful USER registration also requests cooperative idle for this
 * WOW worker. The task list owns its lifetime, not a global observer. */
static HHOOK WINAPI compat_wow_register_idle(int kind,HOOKPROC proc,HINSTANCE module,DWORD tid) {
    HHOOK hook = SetWindowsHookExW(kind,proc,module,tid);
    compat_wow_user_runtime_thread *t = wow_user_runtime_current();
    if (hook && kind == WH_FOREGROUNDIDLE && t && t->thread) t->thread->idle = proc;
    return hook;
}
#define SetWindowsHookExW compat_wow_register_idle
