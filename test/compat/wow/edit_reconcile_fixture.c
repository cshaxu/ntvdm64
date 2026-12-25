#include <windows.h>
BOOL WINAPI compat_wow_edit_reconcile(HWND, WNDPROC, LPCSTR, UINT, BOOL);
#include <stdio.h>
#include <string.h>

/* Exercise the native undo record separately from the guest handle ABI. */
enum compat_wow_test_operation { COMPAT_WOW_TEST_INSERT, COMPAT_WOW_TEST_ERASE, COMPAT_WOW_TEST_REPLACE, COMPAT_WOW_TEST_UNTOUCHED, COMPAT_WOW_TEST_SCROLL };

static int compat_wow_test_check_record(HWND window, WNDPROC proc, BOOL multiline, enum compat_wow_test_operation op)
{
    char before[256] = "Alpha", after[256] = {0}, actual[256];
    LRESULT first, selection;
    int failures = 0;
#define COMPAT_WOW_TEST_CHECK(x) do { if (!(x)) { ++failures; \
    printf("reconcile multi=%d op=%d line=%d %s\n", multiline, op, __LINE__, #x); } } while (0)
#define COMPAT_WOW_TEST_EDIT(m, a, b) CallWindowProcA(proc, window, m, (WPARAM)(a), (LPARAM)(b))
    if (op == COMPAT_WOW_TEST_SCROLL) {
        for (int i = 0; i < 20; ++i) strcat_s(before, sizeof before, "\r\nrow");
    }
    COMPAT_WOW_TEST_CHECK(COMPAT_WOW_TEST_EDIT(WM_SETTEXT, 0, before));
    COMPAT_WOW_TEST_EDIT(EM_SETSEL, strlen(before), strlen(before));
    if (op == COMPAT_WOW_TEST_REPLACE) {
        COMPAT_WOW_TEST_EDIT(EM_SETSEL, 2, 4);
        COMPAT_WOW_TEST_EDIT(EM_REPLACESEL, TRUE, "J");
    } else if (op != COMPAT_WOW_TEST_UNTOUCHED) {
        COMPAT_WOW_TEST_EDIT(WM_CHAR, op == COMPAT_WOW_TEST_ERASE ? VK_BACK : 'X', 1);
    }
    if (op != COMPAT_WOW_TEST_INSERT) COMPAT_WOW_TEST_EDIT(EM_SETSEL, 1, 3);
    COMPAT_WOW_TEST_EDIT(EM_SETMODIFY, FALSE, 0);
    if (op == COMPAT_WOW_TEST_SCROLL) COMPAT_WOW_TEST_EDIT(EM_LINESCROLL, 0, 6);
    first = COMPAT_WOW_TEST_EDIT(EM_GETFIRSTVISIBLELINE, 0, 0);
    selection = COMPAT_WOW_TEST_EDIT(EM_GETSEL, 0, 0);
    COMPAT_WOW_TEST_CHECK(op != COMPAT_WOW_TEST_SCROLL || first > 0);
    COMPAT_WOW_TEST_CHECK(COMPAT_WOW_TEST_EDIT(WM_GETTEXT, sizeof after, after) > 0);
    /* Change a byte outside the undo span in both expected states. */
    before[0] = after[0] = 'Z';
    COMPAT_WOW_TEST_CHECK(compat_wow_edit_reconcile(window, proc, after, (UINT)strlen(after), multiline));
    COMPAT_WOW_TEST_CHECK(COMPAT_WOW_TEST_EDIT(WM_GETTEXT, sizeof actual, actual) && !strcmp(actual, after));
    COMPAT_WOW_TEST_CHECK(COMPAT_WOW_TEST_EDIT(EM_GETSEL, 0, 0) == selection);
    COMPAT_WOW_TEST_CHECK(!COMPAT_WOW_TEST_EDIT(EM_GETMODIFY, 0, 0));
    if (multiline) COMPAT_WOW_TEST_CHECK(COMPAT_WOW_TEST_EDIT(EM_GETFIRSTVISIBLELINE, 0, 0) == first);
    if (op == COMPAT_WOW_TEST_UNTOUCHED) {
        COMPAT_WOW_TEST_CHECK(!COMPAT_WOW_TEST_EDIT(EM_CANUNDO, 0, 0));
    } else {
        /* Further typing must join the insertion that preceded the import. */
        if (op == COMPAT_WOW_TEST_INSERT) {
            COMPAT_WOW_TEST_EDIT(WM_CHAR, 'Y', 1);
            strcat_s(after, sizeof after, "Y");
        }
        COMPAT_WOW_TEST_CHECK(COMPAT_WOW_TEST_EDIT(EM_UNDO, 0, 0));
        COMPAT_WOW_TEST_CHECK(COMPAT_WOW_TEST_EDIT(WM_GETTEXT, sizeof actual, actual) && !strcmp(actual, before));
        COMPAT_WOW_TEST_CHECK(COMPAT_WOW_TEST_EDIT(EM_UNDO, 0, 0));
        COMPAT_WOW_TEST_CHECK(COMPAT_WOW_TEST_EDIT(WM_GETTEXT, sizeof actual, actual) && !strcmp(actual, after));
    }
#undef COMPAT_WOW_TEST_EDIT
#undef COMPAT_WOW_TEST_CHECK
    return failures;
}

int compat_wow_test_wow_edit_reconcile_fixture(void)
{
    WNDCLASSA cls;
    HWND parent;
    int failures = 0;
    if (!GetClassInfoA(NULL, "EDIT", &cls)) return 1;
    parent = CreateWindowExA(0, "STATIC", "", WS_POPUP, 0, 0, 300, 300, NULL, NULL, NULL, NULL);
    if (!parent) return 1;
    for (BOOL multi = FALSE; multi <= TRUE; ++multi) {
        DWORD style = multi ? ES_MULTILINE | ES_AUTOVSCROLL : ES_AUTOHSCROLL;
        HWND window = CreateWindowExA(0, "EDIT", "", WS_CHILD | WS_VISIBLE | style,
            0, 0, 150, 80, parent, NULL, NULL, NULL);
        if (!window) { ++failures; break; }
        for (int op = COMPAT_WOW_TEST_INSERT; op <= (multi ? COMPAT_WOW_TEST_SCROLL : COMPAT_WOW_TEST_UNTOUCHED); ++op)
            failures += compat_wow_test_check_record(window, cls.lpfnWndProc, multi, (enum compat_wow_test_operation)op);
        if (!DestroyWindow(window)) ++failures;
    }
    if (!DestroyWindow(parent)) ++failures;
    return failures;
}
