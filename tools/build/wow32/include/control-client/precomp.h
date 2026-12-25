#ifndef WOW_CONTROL_CLIENT_PRECOMP_H
#define WOW_CONTROL_CLIENT_PRECOMP_H


/* Shared WOW control client bindings. */
#if defined(WOW) || defined(DEBUG)
#error Recovered native control clients require the Release host ABI
#endif
#ifndef WOW_ORIGINAL_EDIT_CLIENT
#error Select the shared original control-client bindings explicitly
#endif

#include <windows.h>
#include <imm.h>
#include <winternl.h>
#include "wow_user_exception_filter.h"
#include "wow_client_user_env.h"
#define PTHREADINFO PWOW_CLIENT_THREADINFO
#include "wow_task_init_bindings.h"
#define TIF_16BIT WOW_TASK_TIF_16BIT
#ifndef VER40
#define VER40 0x0400
#endif
#include "compat/include/wow_control_resource_abi.h"
#include "non-mvdm/public/internal/windows/inc/wingdip.h"
#include "wow_edit_call_bindings.h"
#include "../../../../../src/compat/wow/wow_native_environment_interface.h"
#include "wow_window_client_state_bindings.h"
#if defined(WOW_ORIGINAL_PRIVATE_WORD_GETTER) || defined(WOW_ORIGINAL_DIALOG_GETSET)
/* Selected callers validate and retain local original state before entering
 * these private-word owners. Resource-only observations are not process-owned
 * control storage and must not authorize dereferencing original PED/PDLG. */
#define TestWindowProcess wow_window_client_owns_state
#endif
#ifdef WOW_ORIGINAL_PRIVATE_WORD_SETTER
/* The selected original server body can access only our retained local
 * behavior state. Resource snapshots and foreign/system windows are not
 * an alternate path into native USER private storage. */
#define FCallerOk wow_window_client_owns_state
DWORD WINAPI xxxSetWindowLong(PWND, int, DWORD, BOOL);
#endif
#include "non-mvdm/windows/core/ntuser/client/usercli.h"
/* XP usercli.h: shared x86 pointer-sized setter aliases. */
#ifndef _WIN64
#define NtUserSetWindowLongPtr NtUserSetWindowLong
#define _SetWindowLongPtr _SetWindowLong
#endif

#define ValidateHwnd wow_window_client_validate_window
#define ConnectIfNecessary(...) do { \
    if (!wow_edit_native_ensure_gui_thread()) return 0; \
} while (0)

/* Original C sources use the platform SEH spellings. Preserve their
 * exception bodies and unwind, never turn these into ordinary branches. */
#ifndef try
#define try __try
#endif
#ifndef except
#define except __except
#endif
#ifndef finally
#define finally __finally
#endif
/* Original w32inc/w32wow64.h non-WOW64 pointer conversion. */
#define KPVOID_TO_PVOID(p) (p)
#ifndef CW_FLAGS_ANSI
#define CW_FLAGS_ANSI 0x00000001
#endif
#ifndef MAXUSHORT
#define MAXUSHORT MAXWORD
#endif
#ifndef IS_PTR
/* XP ntuser/inc/user.h:467. */
#define IS_PTR(p) ((((ULONG_PTR)(p)) & ~MAXUSHORT) != 0)
#endif
DWORD GetAppCompatFlags2(WORD);
/* XP w32err.h retail semantics: diagnostics do not evaluate their
 * formatting operands; RIPERR still sets the caller's Win32 error. */
#ifndef FUNCLOG2
#define FUNCLOG2(...)
#endif
#ifndef FUNCLOG1
#define FUNCLOG1(...)
#endif
#ifndef FUNCLOG3
#define FUNCLOG3(...)
#endif
#ifndef RIPMSG0
#define RIPMSG0(level, text) ((void)0)
#endif
#ifndef RIPMSG1
#define RIPMSG1(level, text, a) ((void)0)
#endif
#undef GETAPPVER
#define GETAPPVER() wow_edit_client_info()->dwExpWinVer
#endif
