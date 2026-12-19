#include "precomp.h"
#include <stdio.h>

/* Exercise the selected EDIT body with native sends and thread identity
 * recorded at their actual boundaries. Real FillWindow runs separately. */
static WND control, parent, owner;
static PWND expected;
static BOOL foreign, ansi;
static UINT requested;
static unsigned failures, calls;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL %d\n", __LINE__); } } while (0)

PWND WINAPI wow_window_client_validate_window(HWND window)
{
    return window == control.head.h ? &control : NULL;
}

DWORD WINAPI wow_edit_window_thread_id(PWND window)
{
    CHECK(window == expected);
    return foreign ? 0 : GetCurrentThreadId();
}

LONG WINAPI wow_edit_default_control_color(PWND recipient, UINT message,
    WPARAM dc, LPARAM window, DWORD is_ansi)
{
    CHECK(foreign && recipient == expected && message == requested);
    CHECK(dc == 4 && window == (LPARAM)&control && !!is_ansi == ansi);
    ++calls;
    return 6;
}

LONG WINAPI wow_window_client_send_message(PWND recipient, UINT message,
    WPARAM dc, LPARAM window, BOOL is_ansi)
{
    CHECK(!foreign && recipient == expected && message == requested);
    CHECK(dc == 4 && window == (LPARAM)control.head.h && !!is_ansi == ansi);
    ++calls;
    return 5;
}

#include "edit-brush.inc"

static void check_selection(DWORD style, PWND related_parent, PWND related_owner, PWND recipient)
{
    struct tagED edit = {0};
    unsigned i;
    control.style = style;
    control.spwndParent = related_parent;
    control.spwndOwner = related_owner;
    expected = recipient;
    edit.hwnd = control.head.h;
    for (i = 0; i < 8; ++i) {
        unsigned before = calls;
        foreign = !!(i & 1);
        ansi = !!(i & 2);
        edit.fAnsi = ansi;
        requested = (i & 4) ? WM_CTLCOLORSTATIC : WM_CTLCOLOREDIT;
        CHECK(ECGetControlBrush(&edit, (HDC)(ULONG_PTR)4, requested) ==
            (HBRUSH)(ULONG_PTR)(foreign ? 6 : 5));
        CHECK(calls == before + 1);
    }
}

int __cdecl main(void)
{
    struct tagED invalid = {0};
    control.head.h = (HWND)(ULONG_PTR)1;
    control.head.pSelf = (PVOID)&control;
    CHECK(!ECGetControlBrush(&invalid, (HDC)(ULONG_PTR)4, WM_CTLCOLOREDIT));
    CHECK(calls == 0);
    check_selection(WS_CHILD, &parent, &owner, &parent);
    check_selection(WS_POPUP, &parent, &owner, &owner);
    check_selection(WS_CHILD | WS_POPUP, &parent, &owner, &owner);
    check_selection(0, &parent, &owner, &parent);
    check_selection(WS_POPUP, &parent, NULL, &control);
    check_selection(WS_CHILD, NULL, &owner, &control);
    printf("control_brush_failures=%u calls=%u\n", failures, calls);
    return failures != 0;
}
