#include "wow_user_client_view_layout.h"
#include "wow_window_client_state_bindings.h"
#include "wow_default_window_bindings.h"
#include "wow_task_init_bindings.h"
#include <stdio.h>
#include <stdlib.h>
#include "wow_edit_entry_bindings.h"
PWND _GetNextDlgTabItem(PWND, PWND, BOOL);
PWND _GetNextDlgGroupItem(PWND, PWND, BOOL);
PWND _GetDlgItem(PWND, int);
PWND _FindDlgItem(PWND, DWORD);
VOID xxxCheckDefPushButton(PWND, HWND, HWND);
DWORD WINAPI GetAppCompatFlags(PWOW_CLIENT_THREADINFO);
static wow_task_client_info client;
const wow_task_client_info *WINAPI wow_edit_client_info(void) { return &client; }
static WND desktop, root, first, container, nested, disabled, last, outside;
__declspec(thread) wow_edit_context *wow_edit_current;
PWND WINAPI wow_window_client_desktop(void) { return &desktop; }
static int failures;
/* Restored sibling APIs are not part of this synthetic navigation graph.
 * Fail immediately if an asserted path starts depending on their services. */
BOOL WINAPI wow_native_SetWindowPos(HWND window, HWND after, int x, int y,
    int width, int height, UINT flags)
{
    (void)window; (void)after; (void)x; (void)y;
    (void)width; (void)height; (void)flags; abort();
}
static UINT first_code, last_code, style_writes;
static DWORD default_id;
#define CHECK(x) do { if (!(x)) { printf("FAIL navigation line %d\n", __LINE__); ++failures; } } while (0)
PWND WINAPI wow_window_client_validate_window(HWND window)
{
    PWND nodes[] = {&root, &first, &container, &nested, &last};
    unsigned i;
    for (i = 0; i < ARRAYSIZE(nodes); ++i)
        if (window && nodes[i]->head.h == window) return nodes[i];
    return NULL;
}
LRESULT WINAPI wow_native_SendMessageW(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    PWND node = wow_window_client_validate_window(window);
    UINT *code = node == &first ? &first_code : node == &last ? &last_code : NULL;
    CHECK(node != NULL);
    if (message == WM_GETDLGCODE) return code ? *code : 0;
    if (message == DM_GETDEFID) {
        CHECK(node == &root);
        return MAKELONG(default_id, DC_HASDEFID);
    }
    CHECK(message == BM_SETSTYLE && code && lp == TRUE);
    if (message == BM_SETSTYLE && code) {
        CHECK(wp == BS_PUSHBUTTON || wp == BS_DEFPUSHBUTTON);
        *code = wp == BS_DEFPUSHBUTTON ? DLGC_DEFPUSHBUTTON : DLGC_UNDEFPUSHBUTTON;
        ++style_writes;
    }
    return 0;
}
static void child(PWND node, PWND parent)
{
    node->head.pSelf = (PBYTE)node;
    node->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP;
    node->spwndParent = parent;
}
/* The public Win16 thunks call USER32. Exercise its real HWND validation
 * separately from the retained private WND navigation graph. */
static void verify_user_navigation(void)
{
    HWND parent = CreateWindowExW(0, L"STATIC", NULL, WS_POPUP,
        0, 0, 32, 32, NULL, NULL, NULL, NULL);
    HWND item, stale;
    CHECK(parent != NULL);
    if (!parent) return;
    item = CreateWindowExW(0, L"BUTTON", NULL, WS_CHILD | WS_VISIBLE | WS_TABSTOP,
        0, 0, 8, 8, parent, NULL, NULL, NULL);
    stale = CreateWindowExW(0, L"STATIC", NULL, WS_CHILD,
        0, 0, 8, 8, parent, NULL, NULL, NULL);
    CHECK(item && stale);
    if (item && stale) {
        CHECK(DestroyWindow(stale));
        CHECK(GetNextDlgTabItem(parent, NULL, FALSE) == item);
        CHECK(!GetNextDlgTabItem(stale, item, FALSE));
        CHECK(!GetNextDlgTabItem(parent, stale, FALSE));
        CHECK(!GetNextDlgGroupItem(stale, item, FALSE));
        CHECK(!GetNextDlgGroupItem(parent, stale, FALSE));
    }
    CHECK(DestroyWindow(parent));
}

static void verify_dialog_controls(void)
{
    PWND nodes[] = {&root, &first, &container, &nested, &last};
    unsigned i;
    for (i = 0; i < ARRAYSIZE(nodes); ++i) {
        ZeroMemory(nodes[i], sizeof(*nodes[i]));
        nodes[i]->head.pSelf = (PBYTE)nodes[i];
        nodes[i]->head.h = (HWND)(ULONG_PTR)(i + 1);
    }
    root.spwndParent = &desktop;
    child(&first, &root); child(&container, &root);
    child(&nested, &container); child(&last, &root);
    root.spwndChild = &first; first.spwndNext = &container;
    container.spwndNext = &last; container.spwndChild = &nested;
    container.ExStyle = WS_EX_CONTROLPARENT;
    first.spmenu = (PMENU)1; last.spmenu = (PMENU)2; nested.spmenu = (PMENU)3;
    CHECK(_GetDlgItem(NULL, 1) == NULL);
    CHECK(_GetDlgItem(&root, 1) == &first);
    CHECK(_GetDlgItem(&root, 2) == &last);
    CHECK(_GetDlgItem(&last, 2) == NULL);
    CHECK(_GetDlgItem(&root, 3) == NULL);
    CHECK(_FindDlgItem(&root, 3) == NULL); /* Pre-4.0 direct-child contract. */
    SetWF(&root, WFWIN40COMPAT);
    CHECK(_GetNextDlgTabItem(&root, &first, FALSE) == &nested);
    CHECK(_GetNextDlgTabItem(&root, NULL, FALSE) == &first);
    CHECK(_FindDlgItem(&root, 3) == &nested);
    CHECK(_FindDlgItem(&root, 999) == NULL);
    /* Production withdrawal keeps pinned WND storage and desktop parent,
     * but removes it from the dialog. Original navigation must reject it. */
    first.spwndParent = &desktop;
    CHECK(_GetNextDlgTabItem(&root, &first, FALSE) == NULL);
    CHECK(_GetNextDlgTabItem(&root, &first, TRUE) == NULL);
    first.spwndParent = &root;
    default_id = 1; first_code = DLGC_DEFPUSHBUTTON;
    last_code = DLGC_UNDEFPUSHBUTTON; style_writes = 0;
    xxxCheckDefPushButton(&root, first.head.h, last.head.h);
    CHECK(first_code == DLGC_UNDEFPUSHBUTTON && last_code == DLGC_DEFPUSHBUTTON);
    CHECK(style_writes == 2);
    xxxCheckDefPushButton(&root, last.head.h, nested.head.h);
    CHECK(first_code == DLGC_DEFPUSHBUTTON && last_code == DLGC_UNDEFPUSHBUTTON);
    first.style |= WS_DISABLED;
    first_code = DLGC_UNDEFPUSHBUTTON;
    xxxCheckDefPushButton(&root, NULL, nested.head.h);
    CHECK(first_code == DLGC_UNDEFPUSHBUTTON); /* Disabled default not restyled. */
    first.style &= ~WS_DISABLED;
    first_code = DLGC_DEFPUSHBUTTON;
    xxxCheckDefPushButton(&root, last.head.h, last.head.h);
    CHECK(first_code == DLGC_UNDEFPUSHBUTTON && last_code == DLGC_DEFPUSHBUTTON);
}
static void verify_dialog_groups(void)
{
    PWND nodes[] = {&first, &container, &nested, &last};
    unsigned i;
    ZeroMemory(&root, sizeof(root));
    root.head.pSelf = (PBYTE)&root;
    root.spwndParent = &desktop;
    root.spwndChild = &first;
    for (i = 0; i < ARRAYSIZE(nodes); ++i) {
        ZeroMemory(nodes[i], sizeof(*nodes[i]));
        child(nodes[i], &root);
        nodes[i]->spwndNext = i + 1 < ARRAYSIZE(nodes) ? nodes[i + 1] : NULL;
    }
    first.style |= WS_GROUP;
    nested.style |= WS_DISABLED;
    last.style |= WS_GROUP;
    CHECK(_GetNextDlgGroupItem(&root, &first, FALSE) == &container);
    CHECK(_GetNextDlgGroupItem(&root, &container, FALSE) == &first);
    CHECK(_GetNextDlgGroupItem(&root, &first, TRUE) == &container);
    CHECK(_GetNextDlgGroupItem(&root, &last, FALSE) == &last);
    container.style |= WS_DISABLED;
    CHECK(_GetNextDlgGroupItem(&root, &first, FALSE) == &first);
    container.style &= ~(WS_DISABLED | WS_VISIBLE);
    CHECK(_GetNextDlgGroupItem(&root, &first, TRUE) == &first);
    container.style |= WS_VISIBLE;
    first.style &= ~WS_GROUP;
    last.style &= ~WS_GROUP;
    CHECK(_GetNextDlgGroupItem(&root, &last, FALSE) == &first);
    CHECK(_GetNextDlgGroupItem(&root, &first, TRUE) == &last);
    /* A retained control removed from its parent's live child chain is not
     * a wraparound sentinel. The original iterator repeats the remaining
     * member; a caller waiting to revisit the retired control cannot finish. */
    root.spwndChild = &last;
    first.spwndNext = NULL;
    CHECK(_GetNextDlgGroupItem(&root, &first, FALSE) == &last);
    CHECK(_GetNextDlgGroupItem(&root, &last, FALSE) == &last);
    puts("GROUP_RETIRED_SENTINEL remaining-member-repeats");
}
int __cdecl main(void)
{
    /* Actual original traversal over a retained, consistent synthetic graph.
     * No HWND validator double or host navigation API decides the result.
     * This does not prove production graph publication/lifetime. */
    desktop.head.pSelf = (PBYTE)&desktop;
    root.head.pSelf = (PBYTE)&root;
    desktop.fnid = FNID_DESKTOP;
    root.spwndParent = &desktop;
    root.ExStyle = WS_EX_CONTROLPARENT;
    CHECK(_GetNextDlgTabItem(&root, NULL, FALSE) == &root);
    CHECK(_GetNextDlgTabItem(&root, NULL, TRUE) == NULL);
    child(&first, &root); child(&container, &root);
    child(&nested, &container); child(&disabled, &root);
    child(&last, &root); child(&outside, &desktop);
    root.spwndChild = &first;
    first.spwndNext = &container;
    container.ExStyle = WS_EX_CONTROLPARENT;
    container.spwndChild = &nested;
    container.spwndNext = &disabled;
    disabled.style |= WS_DISABLED;
    disabled.spwndNext = &last;
    CHECK(_GetNextDlgTabItem(&root, NULL, FALSE) == &first);
    CHECK(_GetNextDlgTabItem(&root, &first, FALSE) == &nested);
    CHECK(_GetNextDlgTabItem(&root, &nested, FALSE) == &last);
    CHECK(_GetNextDlgTabItem(&root, &last, FALSE) == &first);
    CHECK(_GetNextDlgTabItem(&root, &first, TRUE) == &last);
    CHECK(_GetNextDlgTabItem(&root, &last, TRUE) == &nested);
    CHECK(_GetNextDlgTabItem(&root, &outside, FALSE) == NULL);
    container.style &= ~WS_VISIBLE;
    CHECK(_GetNextDlgTabItem(&root, &first, FALSE) == &last);
    container.style |= WS_VISIBLE | WS_DISABLED;
    CHECK(_GetNextDlgTabItem(&root, &last, TRUE) == &first);
    /* No eligible tabstop terminates at the original sentinel, rather than
     * spinning or returning a fabricated fallback HWND. */
    first.style &= ~WS_TABSTOP; last.style &= ~WS_TABSTOP;
    CHECK(_GetNextDlgTabItem(&root, NULL, FALSE) == &first);
    verify_user_navigation();
    verify_dialog_controls();
    verify_dialog_groups();
    client.dwCompatFlags = 0;
    SetLastError(0x483);
    CHECK(GetAppCompatFlags(NULL) == 0);
    CHECK(IsGUIThread(FALSE));
    CHECK(GetLastError() == 0x483);
    client.dwCompatFlags = 0x12345678;
    CHECK(GetAppCompatFlags(NULL) == 0x12345678);
    CHECK(GetLastError() == 0x483);
    if (!failures) puts("WOW_DIALOG_NAVIGATION_OK");
    return failures ? 1 : 0;
}
