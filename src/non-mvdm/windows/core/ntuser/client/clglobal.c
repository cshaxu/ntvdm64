/****************************** Module Header ******************************\
* Module Name: clglobal.c
*
* Copyright (c) 1985 - 1999, Microsoft Corporation
*
* This module contains all of USER.DLL's global variables. These are all
* instance-specific, i.e. each client has his own copy of these. In general,
* there shouldn't be much reason to create instance globals.
*
* NOTE: In this case what we mean by global is that this data is shared by
* all threads of a given process, but not shared between processes
* or between the client and the server. None of this data is useful
* (or even accessable) to the server.
*
* History:
* 10-18-90 DarrinM Created.
\***************************************************************************/

#include "precomp.h"
#pragma hdrstop

PSERVERINFO gpsi;
BOOL gfSystemInitialized;       // System has been initialized


PFNWOWTASK16SCHEDNOTIFY pfnWowTask16SchedNotify;

HMODULE ghmodUserApiHook;

#include "wow_registration_provider.h"
#include "wow_edit_storage.h"
#include "wow_user_registration_state.h"
#include "wow_private_user_compat.h"
#include "wow_bitmap_bindings.h"
#include "wow_user_private_access.h"

/* Original registration ABI storage; B owns task/lifecycle orchestration. */
static PFNWOWHANDLERSIN wow_input_handlers;
const struct tagAPFNWOWHANDLERSIN *WINAPI wow_original_registered_callbacks(void)
{
    return &wow_input_handlers;
}
void WINAPI wow_original_set_registered_callbacks(struct tagAPFNWOWHANDLERSIN *input)
{
    wow_input_handlers = *input;
}
/* XP inc/ntcb.h:7814 ClientWOWGetProcModule, same-thread native boundary. */
static WORD WINAPI wow_original_procedure_module(DWORD procedure)
{
    ULONG real;
    if (!wow_input_handlers.pfnGetProcModule16 || !IsWOWProc(procedure)) return 0;
    UnMarkWOWProc(procedure, real);
    return wow_input_handlers.pfnGetProcModule16(real);
}
void WINAPI wow_original_registration_lifecycle(wow_user_task_lifecycle_callbacks *callbacks)
{
    callbacks->get_version = wow_input_handlers.pfnGetExpWinVer;
    callbacks->callback = wow_input_handlers.pfnWowWndProcEx;
    callbacks->procedure_module = wow_original_procedure_module;
    callbacks->allocate16 = wow_input_handlers.pfn16GlobalAlloc;
    callbacks->free16 = wow_input_handlers.pfn16GlobalFree;
    callbacks->announce_dialog = wow_input_handlers.pfnWOWTellWOWThehDlg;
}
wow_window_callback WINAPI wow_original_registration_window_callback(void)
{
    return wow_input_handlers.pfnWowWndProcEx;
}
BOOL WINAPI wow_original_edit_callbacks_ready(wow_edit_callbacks *edit)
{
    const PFNWOWHANDLERSIN *callbacks = wow_original_registered_callbacks();
    if (!callbacks->pfnLocalAlloc || !callbacks->pfnLocalReAlloc ||
            !callbacks->pfnLocalLock || !callbacks->pfnLocalUnlock ||
            !callbacks->pfnLocalSize || !callbacks->pfnLocalFree ||
            !callbacks->pfnWowEditNextWord) {
        SetLastError(ERROR_INVALID_STATE);
        return FALSE;
    }
    edit->alloc = callbacks->pfnLocalAlloc;
    edit->resize = callbacks->pfnLocalReAlloc;
    edit->lock = callbacks->pfnLocalLock;
    edit->unlock = callbacks->pfnLocalUnlock;
    edit->size = callbacks->pfnLocalSize;
    edit->release = callbacks->pfnLocalFree;
    edit->next_word = callbacks->pfnWowEditNextWord;
    return TRUE;
}
/* Indexed by this USER cohort's FNID values, not the WOW producer's version. */
static int aiClassWow[] = {
    WOWCLASS_SCROLLBAR,
    WOWCLASS_ICONTITLE,
    WOWCLASS_MENU,
    WOWCLASS_DESKTOP,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_SWITCHWND,
    WOWCLASS_BUTTON,
    WOWCLASS_COMBOBOX,
    WOWCLASS_COMBOLBOX,
    WOWCLASS_DIALOG,
    WOWCLASS_EDIT,
    WOWCLASS_LISTBOX,
    WOWCLASS_MDICLIENT,
    WOWCLASS_STATIC,
    WOWCLASS_WIN16,    // 2A9
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,     // 2B1
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16,
    WOWCLASS_WIN16
    };

void WINAPI wow_original_registration_exchange(struct tagAPFNWOWHANDLERSIN *input,
    struct tagAPFNWOWHANDLERSOUT *output)
{
    const wow_registration_provider *provider = wow_registration_provider_current();
    wow_original_set_registered_callbacks(input);
    output->dwBldInfo = WOW_USER_BUILD_INFO;
    output->aiWowClass = aiClassWow;
    output->pfnCsCreateWindowEx = registered_create_window_ex;
    output->pfnDirectedYield = registered_directed_yield;
    output->pfnFreeDDEData = provider->free_dde_data;
    output->pfnGetClassWOWWords = provider->class_words;
    output->pfnInitTask = registered_init_task;
    output->pfnRegisterClassWOWA = registered_register_class;
    output->pfnRegisterUserHungAppHandlers = registered_hung_handlers;
    output->pfnServerCreateDialog = wow_user_server_create_dialog;
    output->pfnServerLoadCreateCursorIcon =
        wow_private_user_load_create_cursor_icon;
    output->pfnServerLoadCreateMenu = wow_private_user_load_create_menu;
    output->pfnWOWCleanup = registered_cleanup;
    output->pfnWOWModuleUnload = registered_module_unload;
    output->pfnWOWFindWindow = wow_native_FindWindowA;

    output->pfnWOWLoadBitmapA = wow_bitmap_load;
    output->pfnWowWaitForMsgAndEvent = registered_wait_for_message;
    output->pfnYieldTask = registered_yield_task;
    output->pfnGetFullUserHandle = registered_full_handle;
    output->pfnGetMenuIndex = wow_private_user_get_menu_index;
    output->pfnWowGetDefWindowProcBits =
        wow_private_user_get_def_window_proc_bits;
    output->pfnFillWindow = registered_fill_window;
}
