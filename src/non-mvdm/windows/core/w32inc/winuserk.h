/****************************************************************************
*                                                                           *
* winuserk.h -- New private kernel-mode APIs                                *
*                                                                           *
* Copyright (c) 1985 - 1999, Microsoft Corporation                          *
*                                                                           *
****************************************************************************/

#ifndef _WINUSERK_
#define _WINUSERK_

#include "w32w64.h"

//
// Define API decoration for direct importing of DLL references.
//

#if !defined(_USER32_)
#define WINUSERAPI DECLSPEC_IMPORT
#else
#define WINUSERAPI
#endif

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

typedef struct tagDESKTOP * KPTR_MODIFIER PDESKTOP;

typedef enum _CONSOLECONTROL {
    ConsoleDesktopConsoleThread,     // 0
    ConsoleClassAtom,                // 1
    ConsolePermanentFont,            // 2
    ConsoleSetVDMCursorBounds,       // 3
    ConsoleNotifyConsoleApplication, // 4
    ConsolePublicPalette,            // 5
    ConsoleWindowStationProcess,     // 6
    ConsoleRegisterConsoleIME,       // 7
    ConsoleFullscreenSwitch,         // 8
    ConsoleSetCaretInfo              // 9
} CONSOLECONTROL;

/*
 * Hard error functions
 */

/*
 * Bug 273518 - joejo
 *
 * Adding optimization to bug fix
 */

typedef struct _CONSOLE_CARET_INFO {
    IN HWND hwnd;
    IN RECT rc;
} CONSOLE_CARET_INFO, *PCONSOLE_CARET_INFO;

/*
 * This structure is used to pass a handle and a pointer back
 * for later restoration when setting a CSRSS thread to a desktop.
 */

typedef struct tagDESKRESTOREDATA {
    PDESKTOP pdeskRestore;
    HDESK    hdeskNew;              /*
                                     * This handle is opened to guarantee
                                     * that the desktop stays around and
                                     * active while the CSRSS thread is
                                     * using it.
                                     */
} DESKRESTOREDATA, *PDESKRESTOREDATA;

typedef enum _USERTHREADINFOCLASS {
    UserThreadShutdownInformation,
    UserThreadFlags,
    UserThreadTaskName,
    UserThreadWOWInformation,
    UserThreadHungStatus,
    UserThreadInitiateShutdown,
    UserThreadEndShutdown,
    UserThreadUseDesktop,
    UserThreadPolled,           // obsolete
    UserThreadKeyboardState,    // obsolete
    UserThreadCsrApiPort,
    UserThreadResyncKeyState,   // obsolete
    UserThreadUseActiveDesktop
} USERTHREADINFOCLASS;

typedef enum _USERPROCESSINFOCLASS {
    UserProcessFlags
} USERPROCESSINFOCLASS;

WINUSERAPI
NTSTATUS
NtUserSoundSentry(
    VOID
    );

WINUSERAPI
NTSTATUS
NtUserTestForInteractiveUser(
    IN PLUID pluidCaller
    );

typedef enum _WINDOWINFOCLASS {
    WindowProcess,
    WindowThread,
    WindowActiveWindow,
    WindowFocusWindow,
    WindowIsHung,
    WindowClientBase,
    WindowIsForegroundThread,
    WindowDefaultImeWindow,
    WindowDefaultInputContext,
    WindowActiveDefaultImeWindow,
} WINDOWINFOCLASS;

HANDLE
NtUserQueryWindow(
    IN HWND hwnd,
    IN WINDOWINFOCLASS WindowInformation
    );

typedef enum _USERTHREADSTATECLASS {
    UserThreadStateFocusWindow,
    UserThreadStateActiveWindow,
    UserThreadStateCaptureWindow,
    UserThreadStateDefaultImeWindow,
    UserThreadStateDefaultInputContext,
    UserThreadStateInputState,
    UserThreadStateCursor,
    UserThreadStateChangeBits,
    UserThreadStatePeekMessage,
    UserThreadStateExtraInfo,
    UserThreadStateInSendMessage,
    UserThreadStateMessageTime,
    UserThreadStateIsForeground,
// #if defined(FE_IME)
    UserThreadStateImeCompatFlags,
    UserThreadStatePreviousKeyboardLayout,
    UserThreadStateIsWinlogonThread,
    UserThreadStateNeedsSecurity,
// #endif
    UserThreadStateIsConImeThread,
    UserThreadConnect,
} USERTHREADSTATECLASS;

ULONG_PTR
NtUserGetThreadState(
    IN USERTHREADSTATECLASS ThreadState);

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* !_WINUSERK_ */
