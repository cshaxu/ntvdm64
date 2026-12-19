/****************************** Module Header ******************************\
* Module Name: ntuser.h
*
* Copyright (c) 1985 - 1999, Microsoft Corporation
*
* This header file contains all kernel mode entry points
*
* History:
* 03-22-95 JimA         Created.
\***************************************************************************/

#ifndef _NTUSER_
#define _NTUSER_

#include "w32wow64.h"

#ifndef W32KAPI
#define W32KAPI  DECLSPEC_ADDRSAFE
#endif

#include "usercall.h"

#ifdef GENERIC_INPUT

W32KAPI
UINT
NtUserGetRawInputBuffer(
    OUT PRAWINPUT pData OPTIONAL,
    IN PUINT pcbSize,
#ifdef LATER
    IN DWORD dwFlags,
#endif
    IN UINT cbSizeHeader);

#endif // GENERIC_INPUT

W32KAPI
BOOL
NtUserMoveWindow(
    IN HWND hwnd,
    IN int x,
    IN int y,
    IN int cx,
    IN int cy,
    IN BOOL fRepaint);

#ifdef _WIN64
#else
#endif

W32KAPI
BOOL
NtUserSetWindowPos(
    IN HWND hwnd,
    IN HWND hwndInsertAfter,
    IN int x,
    IN int y,
    IN int cx,
    IN int cy,
    IN UINT dwFlags);

W32KAPI
BOOL
NtUserFillWindow(
    IN HWND hwndBrush,
    IN HWND hwndPaint,
    IN HDC hdc,
    IN HBRUSH hbr);

W32KAPI
PCLS
NtUserGetWOWClass(
    IN HINSTANCE hInstance,
    IN PUNICODE_STRING pString);

W32KAPI
BOOL
NtUserCloseClipboard(
    VOID);

W32KAPI
BOOL
NtUserEmptyClipboard(
    VOID);

W32KAPI
BOOL
NtUserDeleteMenu(
    IN HMENU hmenu,
    IN UINT nPosition,
    IN UINT dwFlags);

W32KAPI
BOOL
NtUserDestroyMenu(
    IN HMENU hmenu);

W32KAPI
BOOL
NtUserDestroyWindow(
    IN HWND hwnd);

W32KAPI
BOOL
NtUserGetWindowPlacement(
    IN HWND hwnd,
    OUT PWINDOWPLACEMENT pwp);

W32KAPI
BOOL
NtUserThunkedMenuItemInfo(
    IN HMENU hMenu,
    IN UINT nPosition,
    IN BOOL fByPosition,
    IN BOOL fInsert,
    IN LPMENUITEMINFOW lpmii,
    IN PUNICODE_STRING pstrItem OPTIONAL);

W32KAPI
BOOL
NtUserThunkedMenuInfo(
    IN HMENU hMenu,
    IN LPCMENUINFO lpmi);

W32KAPI
HBRUSH
NtUserGetControlBrush(
    IN HWND hwnd,
    IN HDC hdc,
    IN UINT msg);

W32KAPI
HBRUSH
NtUserGetControlColor(
    IN HWND hwndParent,
    IN HWND hwndCtl,
    IN HDC hdc,
    IN UINT msg);

W32KAPI
HWND
NtUserGetForegroundWindow(
    VOID);

W32KAPI
HMENU
NtUserGetSystemMenu(
    IN HWND hwnd,
    IN BOOL bRevert);

W32KAPI
BOOL
NtUserHideCaret(
    IN HWND hwnd);

W32KAPI
BOOL
NtUserInvalidateRect(
    IN HWND hwnd,
    IN CONST RECT *prect OPTIONAL,
    IN BOOL bErase);

W32KAPI
BOOL
NtUserIsClipboardFormatAvailable(
    IN UINT nFormat);

W32KAPI
BOOL
NtUserKillTimer(
    IN HWND hwnd,
    IN UINT_PTR nIDEvent);

W32KAPI
BOOL
NtUserScrollWindowEx(
    IN HWND hwnd,
    IN int XAmount,
    IN int YAmount,
    IN CONST RECT *pRect OPTIONAL,
    IN CONST RECT *pClipRect OPTIONAL,
    IN HRGN hrgnUpdate,
    OUT LPRECT prcUpdate OPTIONAL,
    IN UINT flags);

W32KAPI
HWND
NtUserSetActiveWindow(
    IN HWND hwnd);

W32KAPI
HWND
NtUserSetCapture(
    IN HWND hwnd);

W32KAPI
HCURSOR
NtUserSetCursor(
    IN HCURSOR hCursor);

W32KAPI
HWND
NtUserSetFocus(
    IN HWND hwnd);

W32KAPI
BOOL
NtUserSetMenu(
    IN HWND  hwnd,
    IN HMENU hmenu,
    IN BOOL  fRedraw);

W32KAPI
BOOL
NtUserSetMenuContextHelpId(
    IN HMENU hMenu,
    IN DWORD dwContextHelpId);

W32KAPI
BOOL
NtUserSetMenuFlagRtoL(
    IN HMENU hMenu);

W32KAPI
HWND
NtUserSetParent(
    IN HWND hwndChild,
    IN HWND hwndNewParent);

W32KAPI
int
NtUserSetScrollInfo(
    IN HWND hwnd,
    IN int nBar,
    IN LPCSCROLLINFO pInfo,
    IN BOOL fRedraw);

W32KAPI
LONG
NtUserSetWindowLong(
    IN HWND hwnd,
    IN int nIndex,
    IN LONG dwNewLong,
    IN BOOL bAnsi);

#ifdef _WIN64
W32KAPI
LONG_PTR
NtUserSetWindowLongPtr(
    IN HWND hwnd,
    IN int nIndex,
    IN LONG_PTR dwNewLong,
    IN BOOL bAnsi);
#else
#define NtUserSetWindowLongPtr  NtUserSetWindowLong
#endif

W32KAPI
BOOL
NtUserShowCaret(
    IN HWND hwnd);

W32KAPI
BOOL
NtUserShowWindow(
    IN HWND hwnd,
    IN int nCmdShow);

W32KAPI
BOOL
NtUserTrackMouseEvent(
    IN OUT LPTRACKMOUSEEVENT lpTME
    );

W32KAPI
BOOL
NtUserTrackPopupMenuEx(
    IN HMENU hMenu,
    IN UINT uFlags,
    IN int x,
    IN int y,
    IN HWND hwnd,
    IN CONST TPMPARAMS *pparamst OPTIONAL);

W32KAPI
HDC
NtUserBeginPaint(
    IN HWND hwnd,
    OUT LPPAINTSTRUCT lpPaint);

W32KAPI
BOOL
NtUserCreateCaret(
    IN HWND hwnd,
    IN HBITMAP hBitmap,
    IN int nWidth,
    IN int nHeight);

W32KAPI
BOOL
NtUserEndPaint(
    IN HWND hwnd,
    IN CONST PAINTSTRUCT *lpPaint);

W32KAPI
HDC
NtUserGetDC(
    IN HWND hwnd);

W32KAPI
HDC
NtUserGetDCEx(
    IN HWND hwnd,
    IN HRGN hrgnClip,
    IN DWORD flags);

W32KAPI
BOOL
NtUserRedrawWindow(
    IN HWND hwnd,
    IN CONST RECT *lprcUpdate OPTIONAL,
    IN HRGN hrgnUpdate,
    IN UINT flags);

W32KAPI
BOOL
NtUserScrollDC(
    IN HDC hDC,
    IN int dx,
    IN int dy,
    IN CONST RECT *lprcScroll OPTIONAL,
    IN CONST RECT *lprcClip OPTIONAL,
    IN HRGN hrgnUpdate,
    OUT LPRECT lprcUpdate OPTIONAL);

W32KAPI
BOOL
NtUserWaitMessage(
    VOID);

W32KAPI
BOOL
NtUserGetCaretPos(
    OUT LPPOINT lpPoint);

W32KAPI
BOOL
NtUserDefSetText(
    IN HWND hwnd,
    IN PLARGE_STRING Text OPTIONAL);

W32KAPI
NTSTATUS
NtUserTestForInteractiveUser(
    IN PLUID pluidCaller);

W32KAPI
BOOL
NtUserSetWindowFNID(
    IN HWND hwnd,
    IN WORD fnid);

W32KAPI
VOID
NtUserAlterWindowStyle(
    IN HWND hwnd,
    IN DWORD mask,
    IN DWORD flags);

W32KAPI
VOID
NtUserSetThreadState(
    IN DWORD dwFlags,
    IN DWORD dwMask);

W32KAPI
ULONG_PTR
NtUserGetThreadState(
    IN USERTHREADSTATECLASS ThreadState);

W32KAPI
HWND
NtUserCreateWindowEx(
    IN DWORD dwExStyle,
    IN PLARGE_STRING pstrNVClassName,
    IN PLARGE_STRING pstrClassName,
    IN PLARGE_STRING pstrWindowName OPTIONAL,
    IN DWORD dwStyle,
    IN int x,
    IN int y,
    IN int nWidth,
    IN int nHeight,
    IN HWND hwndParent,
    IN HMENU hmenu,
    IN HANDLE hModule,
    IN LPVOID pParam,
    IN DWORD dwFlags,
    IN PACTIVATION_CONTEXT pActCtx);

W32KAPI
BOOL
NtUserDragDetect(
    IN HWND hwnd,
    IN POINT pt);

W32KAPI
UINT_PTR
NtUserSetSystemTimer(
    IN HWND hwnd,
    IN UINT_PTR nIDEvent,
    IN DWORD dwElapse,
    IN WNDPROC pTimerFunc);

W32KAPI
ULONG_PTR
NtUserGetCPD(
    IN HWND hwnd,
    IN DWORD options,
    IN ULONG_PTR dwData);

W32KAPI
BOOL
NtUserGetClassInfo(
    IN HINSTANCE hInstance OPTIONAL,
    IN PUNICODE_STRING pstrClassName,
    IN OUT LPWNDCLASSEXW lpWndClass,
    OUT LPWSTR *ppszMenuName,
    IN BOOL bAnsi);

W32KAPI
int
NtUserGetClassName(
    IN HWND hwnd,
    IN BOOL bReal,
    IN OUT PUNICODE_STRING pstrClassName);

W32KAPI
UINT
NtUserGetAtomName(
    IN ATOM atom,
    IN OUT PUNICODE_STRING pstrAtomName);

W32KAPI
int
NtUserGetClipboardFormatName(
    IN UINT format,
    OUT LPWSTR lpszFormatName,
    IN UINT chMax);

W32KAPI
BOOL
NtUserGetKeyboardLayoutName(
    IN OUT PUNICODE_STRING pstrKLID);

W32KAPI
ATOM
NtUserRegisterClassExWOW(
    IN WNDCLASSEX *lpWndClass,
    IN PUNICODE_STRING pstrClassName,
    IN PUNICODE_STRING pstrClassNameVer,
    IN PCLSMENUNAME pcmn,
    IN WORD fnid,
    IN DWORD dwFlags,
    IN LPDWORD pdwWOWstuff OPTIONAL);

W32KAPI
BOOL
NtUserUnregisterClass(
    IN PUNICODE_STRING pstrClassName,
    IN HINSTANCE hInstance,
    OUT PCLSMENUNAME pcmn);

W32KAPI
HANDLE
NtUserQueryWindow(
    IN HWND hwnd,
    IN WINDOWINFOCLASS WindowInfo);

W32KAPI
LRESULT
NtUserMessageCall(
    IN HWND hwnd,
    IN UINT msg,
    IN WPARAM wParam,
    IN LPARAM lParam,
    IN ULONG_PTR xParam,
    IN DWORD xpfnProc,
    IN BOOL bAnsi);

W32KAPI
NTSTATUS
NtUserSoundSentry(VOID);

#endif  // _NTUSER_
