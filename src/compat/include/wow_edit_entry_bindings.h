#ifndef WOW_EDIT_ENTRY_BINDINGS_H
#define WOW_EDIT_ENTRY_BINDINGS_H
#include <windows.h>
#include "wow_window_client_state_bindings.h"

typedef struct wow_control_entry_provider {
    WORD button_fnid, edit_fnid, combo_fnid, list_fnid, combo_list_fnid;
} wow_control_entry_provider;
BOOL WINAPI wow_control_entry_bind(const wow_control_entry_provider *);
const wow_control_entry_provider *WINAPI wow_control_original_provider(void);

/* ADAPTER-WOW-058: shared drawing and dialog inputs.
 * An invocation owns this snapshot; it is not modern USER's SERVERINFO. */
#pragma push_macro("ptCursor")
#undef ptCursor
typedef struct wow_edit_context {
    int cxSysFontChar, cySysFontChar;
    TEXTMETRICW tmSysFont;
    RECT screen_rect; /* Original clinit DISPLAY desktop-resolution input. */
    union {
        UINT BitCount; /* XP SERVERINFO spelling, same captured display depth. */
        struct { UINT BitCount; } screen;
    };
    struct tagOEMBITMAPINFO *oembmi; /* Borrowed immutable button metadata. */
    DWORD PUSIFlags;
    ATOM atomSysClass[23]; /* XP ICLS view of the existing process class atoms. */
    /* Dialog-only inputs. */
    BOOL fSnapTo;
    BOOL bKeyboardPref;
    int dmLogPixels;
    POINT ptCursor;
    HFONT hMsgFont;
    RECT rcWork;
} wow_edit_context;
#pragma pop_macro("ptCursor")
extern __declspec(thread) wow_edit_context *wow_edit_current;
struct wow_window_words_binding;
struct wow_native_edit **wow_edit_slot(struct wow_window_words_binding *);
BOOL wow_edit_notify(WPARAM, LPARAM);
/* Display/system-font snapshot; preferences and class atoms have separate consumers. */
BOOL WINAPI wow_control_capture_drawing_context(wow_edit_context *);
#ifdef WOW_ORIGINAL_EDIT_CLIENT
#define gpsi wow_edit_current
#endif

/* Scoped entries for the native EDIT class. Native HWND
 * registration, class selection and terminal ownership remain with their
 * existing bindings. These entries do not allocate another window registry. */
LRESULT CALLBACK wow_edit_window_procA(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK wow_edit_window_procW(HWND, UINT, WPARAM, LPARAM);
/* Original client control selection, shared by class binding, explicit
 * creation and task-exit patching. NULL means this group does not own it. */
WNDPROC WINAPI wow_control_client_procedure(WORD fnid, BOOL unicode);
/* Terminal owner calls while HWND identity is still enrolled. Establishes
 * the same task/borrow permission as normal EDIT entry, then invokes the
 * canonical EDIT/ComboBox/ListBox finalizer after application destruction
 * dispatch and before retirement, never the application subclass. */
BOOL WINAPI wow_control_finalize_bound(HWND);
#endif
