#ifndef WOW_DIALOG_CREATION_BINDING_H
#define WOW_DIALOG_CREATION_BINDING_H

#include <windows.h>

HANDLE WINAPI wow_dialog_allocate_ds(void);
VOID WINAPI wow_dialog_announce(HWND);

/* Borrowed only while USER32 creates the dialog and its template children. */
typedef struct wow_dialog_request {
    HANDLE module;
    LPCDLGTEMPLATE resource;
    HWND owner;
    DLGPROC procedure;
    LPARAM parameter;
    UINT flags;
    BOOL modal;
    INT_PTR result;
    BOOL initialized;
    HMENU menu;
} wow_dialog_request;

INT_PTR WINAPI wow_window_create_dialog(wow_dialog_request *);
BOOL WINAPI wow_dialog_start_message(HWND, UINT);
VOID WINAPI wow_dialog_release_ds(HANDLE);

HWND WINAPI wow_user_server_create_dialog(HANDLE, LPDLGTEMPLATE, DWORD, HWND,
    DLGPROC, LONG, UINT);
int WINAPI wow_user_dialog_box_indirect_param(HINSTANCE, LPCDLGTEMPLATEW, HWND,
    DLGPROC, LPARAM, UINT);
/* Original modal/modeless keyboard processing shares one scoped entry. */
BOOL WINAPI wow_dialog_messageA(HWND, LPMSG);
BOOL WINAPI wow_dialog_messageW(HWND, LPMSG);

#endif
