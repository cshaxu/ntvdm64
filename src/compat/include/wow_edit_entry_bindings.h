#ifndef WOW_EDIT_ENTRY_BINDINGS_H
#define WOW_EDIT_ENTRY_BINDINGS_H
#include <windows.h>
#include "wow_window_client_state_bindings.h"

typedef struct wow_control_entry_provider {
    WNDPROC edit_a, edit_w, combo_a, combo_w, list_a, list_w;
    WNDPROC combo_list_a, combo_list_w, button_a, button_w;
    TIMERPROC caret;
    WORD button_fnid, edit_fnid, combo_fnid, list_fnid, combo_list_fnid;
    UINT edit_class_index, combo_list_class_index;
    BOOL (WINAPI *caret_ready)(struct tagWND *);
    BOOL (WINAPI *combo_info)(HWND, struct tagWND *, PCOMBOBOXINFO, BOOL *);
    BOOL (WINAPI *finalize)(HWND);
} wow_control_entry_provider;
BOOL WINAPI wow_control_entry_bind(const wow_control_entry_provider *);
const wow_control_entry_provider *WINAPI wow_control_original_provider(void);

/* ADAPTER-WOW-058: finite EDIT and recovered list/combo system inputs.
 * An invocation owns this snapshot; it is not modern USER's SERVERINFO. */
#pragma push_macro("ptCursor")
#undef ptCursor
typedef struct wow_edit_context {
    int wMaxLeftOverlapChars, wMaxRightOverlapChars;
    int cxSysFontChar, cySysFontChar;
    TEXTMETRICW tmSysFont;
    RECT screen_rect; /* Original clinit DISPLAY desktop-resolution input. */
    union {
        UINT BitCount; /* XP SERVERINFO spelling, same captured display depth. */
        struct { UINT BitCount; } screen;
    };
    struct tagOEMBITMAPINFO *oembmi; /* Borrowed immutable button metadata. */
    UINT dtLBSearch, dtScroll, dtCaretBlink, ucWheelScrollLines;
    DWORD PUSIFlags;
    UINT uCaretWidth;
    MONITORINFO monitor; /* Borrowed only until the next monitor query in this call. */
    ATOM atomSysClass[23]; /* XP ICLS view of the existing process class atoms. */
    /* Dialog-only inputs; ordinary EDIT capture leaves these unused. */
    BOOL fSnapTo;
    BOOL bKeyboardPref;
    int dmLogPixels;
    POINT ptCursor;
    HFONT hMsgFont;
    RECT rcWork;
} wow_edit_context;
#pragma pop_macro("ptCursor")
extern __declspec(thread) wow_edit_context *wow_edit_current;
/* Original clglobal.c owns this process-wide partial-wheel accumulator.
 * Unlike per-call metric inputs, it must survive entry/context restoration. */
extern int gcWheelDelta;
BOOL WINAPI wow_edit_capture_context(wow_edit_context *);
/* Display/system-font snapshot; preferences and class atoms have separate consumers. */
BOOL WINAPI wow_control_capture_drawing_context(wow_edit_context *);
MONITORINFO *WINAPI wow_control_monitor(HWND, DWORD);
#ifdef WOW_ORIGINAL_EDIT_CLIENT
#define gpsi wow_edit_current
#endif

/* Canonical scoped entries for the recovered original editor. Native HWND
 * registration, class selection and terminal ownership remain with their
 * existing bindings. These entries do not allocate another window registry. */
LRESULT CALLBACK wow_edit_window_procA(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK wow_edit_window_procW(HWND, UINT, WPARAM, LPARAM);
/* Original client control selection, shared by class binding, explicit
 * creation and task-exit patching. NULL means this group does not own it. */
WNDPROC WINAPI wow_control_client_procedure(WORD fnid, BOOL unicode);
/* Ordinary control timers; only the original list caret callback is admitted.
 * NULL callbacks remain ordinary WM_TIMER delivery, not system timers. */
UINT_PTR WINAPI wow_control_set_timer(HWND, UINT_PTR, DWORD, TIMERPROC);
/* Terminal owner calls while HWND identity is still enrolled. Establishes
 * the same task/borrow permission as normal EDIT entry, then invokes the
 * canonical EDIT/ComboBox/ListBox finalizer selected by initialized FNID. */
BOOL WINAPI wow_control_finalize_bound(HWND);
/* Internal scoped operation, declared without exposing private WND layout. */
BOOL WINAPI wow_control_finalize_window(HWND);
/* Same-thread original CBOX -> public renderer input, never native PCBOX. */
BOOL WINAPI wow_control_get_combo_info(HWND,PCOMBOBOXINFO);
#endif
