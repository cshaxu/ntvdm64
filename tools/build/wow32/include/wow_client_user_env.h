#ifndef WOW_CLIENT_USER_ENV_H
#define WOW_CLIENT_USER_ENV_H
#include <windows.h>
#include <winternl.h>

#include "wow_user_client_view_layout.h"
#include <imm.h>
#pragma push_macro("PTHREADINFO")
#define PTHREADINFO PWOW_CLIENT_THREADINFO
#include "non-mvdm/windows/core/ntuser/client/usercli.h"
#pragma pop_macro("PTHREADINFO")

#ifndef STATUS_SUCCESS
#define STATUS_SUCCESS ((NTSTATUS)0)
#endif
#ifndef STATUS_NO_MEMORY
#define STATUS_NO_MEMORY ((NTSTATUS)0xC0000017L)
#endif
/* Original usercli.h owns the native heap operation macros. */
#define UserSetLastError SetLastError
#define pUserHeap GetProcessHeap()
#endif
