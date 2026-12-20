#ifndef WOW_EDIT_MEMORY_BINDINGS_H
#define WOW_EDIT_MEMORY_BINDINGS_H
#include "wow_user_client_view_layout.h"
#include "wow_user_registered_callbacks.h"

/* Original dialog creation owns the shared Win16 EDIT data segment. */
#define pfn16GlobalAlloc (wow_user_registered_callbacks()->pfn16GlobalAlloc)
#define pfn16GlobalFree (wow_user_registered_callbacks()->pfn16GlobalFree)
#define pfnGetExpWinVer (wow_user_registered_callbacks()->pfnGetExpWinVer)
#define pfnWOWTellWOWThehDlg (wow_user_registered_callbacks()->pfnWOWTellWOWThehDlg)

/* Original retail UserAssert does not evaluate its argument. */
#ifndef UserAssert
#define UserAssert(condition) ((void)0)
#endif

HANDLE WINAPI GetEditDS(void);
VOID WINAPI ReleaseEditDS(HANDLE);
VOID WINAPI TellWOWThehDlg(HWND);
#endif
