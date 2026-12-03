#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include "wow_edit_native_bindings.h"
#define WOW_ORIGINAL_LARGE_STRING_LAYOUT
#include "compat/include/opennt_user_multipass.h"
VOID RtlInitLargeUnicodeString(PLARGE_UNICODE_STRING, LPCWSTR, UINT);
VOID RtlInitLargeAnsiString(PLARGE_ANSI_STRING, LPCSTR, UINT);
DWORD FindCharPosition(LPWSTR, WCHAR);
UINT TextCopy(PLARGE_UNICODE_STRING, LPWSTR, UINT);
DWORD wcsncpycch(LPWSTR, LPCWSTR, DWORD);
LONG GetPrefixCount(LPCWSTR, int, LPWSTR, int);
BOOL WINAPI PSMGetTextExtent(HDC, LPCWSTR, int, PSIZE);
BOOL RtlMBMessageWParamCharToWCS(DWORD, WPARAM *);
BOOL RtlWCSMessageWParamCharToMB(DWORD, WPARAM *);
USHORT WINAPI OpenNtUserThreadCodePage(VOID);
#include "compat/include/wow_native_text_descriptor.h"
void WINAPI wow_original_text_capture(wow_native_text_descriptor *, const LARGE_STRING *);
static int failures;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (0)
/* Compile the real provider with only native discovery calls substituted.
 * The input language deliberately differs from the layout-file language. */
static unsigned layout_case, charset_calls;
static BOOL WINAPI fixture_layout_name(LPWSTR name)
{
    SetLastError(ERROR_ACCESS_DENIED);
    if (layout_case == 2) return FALSE;
    wcscpy(name, layout_case == 1 ? L"00010419" : L"00000409");
    return TRUE;
}
static HKL WINAPI fixture_input_layout(DWORD thread)
{
    (void)thread;
    return (HKL)(ULONG_PTR)0x04090409;
}
static BOOL WINAPI fixture_charset(DWORD *source, LPCHARSETINFO result, DWORD flags)
{
    ++charset_calls;
    CHECK(flags == TCI_SRCLOCALE);
    CHECK((ULONG_PTR)source == (layout_case == 1 ? 0x0419 : 0x0409));
    SetLastError(ERROR_INVALID_PARAMETER);
    if (layout_case == 3) return FALSE;
    ZeroMemory(result, sizeof(*result));
    result->ciACP = layout_case == 1 ? 1251 : layout_case == 4 ? 0x10000 : 1252;
    return TRUE;
}
#define GetKeyboardLayoutNameW fixture_layout_name
#define GetKeyboardLayout fixture_input_layout
#define TranslateCharsetInfo fixture_charset
#define OpenNtUserThreadCodePage fixture_thread_codepage
#define OpenNtUserRtlAllocMem fixture_alloc_mem
#define OpenNtUserRtlFreeMem fixture_free_mem
#include "../../../src/compat/ntuser_rtl_compat.c"
#undef GetKeyboardLayoutNameW
#undef GetKeyboardLayout
#undef TranslateCharsetInfo
#undef OpenNtUserThreadCodePage
#undef OpenNtUserRtlAllocMem
#undef OpenNtUserRtlFreeMem
static void layout_codepage_contract(void)
{
    static const USHORT expected[] = {1252, 1251, CP_ACP, CP_ACP, CP_ACP};
    WCHAR name[KL_NAMELENGTH];
    CHARSETINFO charset;
    USHORT native_expected = CP_ACP;
    for (layout_case = 0; layout_case < ARRAYSIZE(expected); ++layout_case) {
        charset_calls = 0;
        SetLastError(0x447119);
        CHECK(fixture_thread_codepage() == expected[layout_case]);
        CHECK(GetLastError() == 0x447119);
        CHECK(charset_calls == (layout_case == 2 ? 0u : 1u));
    }
    if (GetKeyboardLayoutNameW(name) &&
        TranslateCharsetInfo((DWORD *)(ULONG_PTR)wcstoul(name + 4, NULL, 16),
            &charset, TCI_SRCLOCALE) && charset.ciACP <= 0xffffu)
        native_expected = (USHORT)charset.ciACP;
    SetLastError(0x447119);
    CHECK(OpenNtUserThreadCodePage() == native_expected);
    CHECK(GetLastError() == 0x447119);
}
DWORD RtlGetExpWinVer(HANDLE);
static void expected_version_contract(void)
{
    BYTE *image = VirtualAlloc(NULL, 65536, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    PIMAGE_DOS_HEADER dos;
    PIMAGE_NT_HEADERS nt;
    DWORD previous;
    CHECK(RtlGetExpWinVer(NULL) == 0x030a);
    CHECK(RtlGetExpWinVer((HANDLE)(ULONG_PTR)0x1234) == 0x030a);
    CHECK(image != NULL);
    if (!image) return;
    /* An aligned allocation with no PE header exercises XP's NULL-header path. */
    CHECK(RtlGetExpWinVer(image) == 0x030a);
    dos = (PIMAGE_DOS_HEADER)image;
    dos->e_magic = IMAGE_DOS_SIGNATURE;
    dos->e_lfanew = 0x80;
    nt = (PIMAGE_NT_HEADERS)(image + dos->e_lfanew);
    nt->Signature = IMAGE_NT_SIGNATURE;
    nt->OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR_MAGIC;
    nt->OptionalHeader.MajorSubsystemVersion = 4;
    nt->OptionalHeader.MinorSubsystemVersion = 10;
    CHECK(RtlGetExpWinVer(image) == 0x040a);
    nt->OptionalHeader.MajorSubsystemVersion = 1;
    CHECK(RtlGetExpWinVer(image) == 0x030a);
    CHECK(VirtualProtect(image, 65536, PAGE_NOACCESS, &previous));
    CHECK(RtlGetExpWinVer(image) == 0x030a);
    CHECK(VirtualFree(image, 0, MEM_RELEASE));
}
static void descriptor_contract(void)
{
    LARGE_STRING original = {0};
    wow_native_text_descriptor native;
    WCHAR text[] = L"bounded";
    unsigned ansi;
    CHECK(!wow_native_text_bind(NULL));
    CHECK(wow_native_text_bind(wow_original_text_capture));
    for (ansi = 0; ansi < 2; ++ansi) {
        original.Length = 4;
        original.MaximumLength = 0x7fffffff;
        original.bAnsi = ansi;
        original.Buffer = text;
        memset(&native, 0xa5, sizeof(native));
        SetLastError(0x447120);
        wow_native_text_capture(&native, &original);
        CHECK(native.length == 4 && native.buffer == (ULONG)(ULONG_PTR)text);
        CHECK(native.buffer_upper == 0);
        CHECK(native.maximum_length_and_ansi == (0x7fffffffu | (ansi << 31)));
        CHECK(GetLastError() == 0x447120 && original.Length == 4);
    }
    CHECK(wow_native_text_bind(wow_original_text_capture));
}
int MBToWCSEx(WORD, LPCSTR, int, LPWSTR *, int, BOOL);
static void counted_conversion_contract(void)
{
    WCHAR buffer[8];
    LPWSTR out = buffer;
    int count;
    buffer[3] = L'!';
    count = MBToWCSEx(CP_ACP, "abc", -2, &out, 8, FALSE);
    CHECK(count == 3 && !wmemcmp(buffer, L"abc", 3) && buffer[3] == L'!');
    count = MBToWCSEx(CP_ACP, "abc", -1, &out, 8, FALSE);
    CHECK(count == 4 && buffer[3] == 0);
    buffer[0] = L'!';
    CHECK(MBToWCSEx(CP_ACP, "", -2, &out, 8, FALSE) == 0);
    CHECK(buffer[0] == L'!');
    CHECK(MBToWCSEx(CP_ACP, "abc", -3, &out, 8, FALSE) == 0);
    CHECK(buffer[0] == L'!');
    out = NULL;
    CHECK(MBToWCSEx(CP_ACP, "abc", -2, &out, -1, TRUE) == 3);
    CHECK(out && !wmemcmp(out, L"abc", 3));
    if (out) CHECK(LocalFree(out) == NULL);
}
static void message_character_contract(void)
{
    static const UINT messages[] = { WM_CHAR, WM_CHARTOITEM,
        EM_SETPASSWORDCHAR, WM_DEADCHAR, WM_SYSCHAR, WM_SYSDEADCHAR, WM_MENUCHAR };
    unsigned i;
    WPARAM value;
    SetLastError(0x447119);
    (void)OpenNtUserThreadCodePage();
    CHECK(GetLastError() == 0x447119);
    for (i = 0; i < ARRAYSIZE(messages); ++i) {
        value = 0x4241;
        CHECK(RtlMBMessageWParamCharToWCS(messages[i], &value));
        CHECK(value == 0x00420041); /* Two characters, not only the low byte. */
        CHECK(RtlWCSMessageWParamCharToMB(messages[i], &value));
        CHECK(value == 0x4241); /* Original reverse path preserves both characters. */
        value = 'A';
        CHECK(RtlMBMessageWParamCharToWCS(messages[i], &value));
        CHECK(value == 'A');
    }
    value = 0xdeadbeef;
    CHECK(RtlMBMessageWParamCharToWCS(WM_USER, &value));
    CHECK(value == 0xdeadbeef);
    CHECK(RtlWCSMessageWParamCharToMB(WM_USER, &value));
    CHECK(value == 0xdeadbeef);
}
static void password_transform_boundary(void)
{
    /* Original sertl.c fixed-seed byte vector, including odd byte lengths.
     * This tests the RTL leaf, not EDIT's ECLock/ECUnlock or guest lifecycle. */
    const BYTE plain[] = {0x41, 0, 0x42, 0, 0xa5};
    const BYTE encoded[] = {0x16, 0x43, 0x54, 0x01};
    BYTE bytes[sizeof(plain)], seed;
    UNICODE_STRING string;
    USHORT length, i;
    for (length = 0; length <= 4; ++length) {
        CopyMemory(bytes, plain, sizeof(bytes));
        string.Buffer = (PWSTR)bytes;
        string.Length = length;
        string.MaximumLength = sizeof(bytes);
        seed = 0x55;
        RtlRunEncodeUnicodeString(&seed, &string);
        CHECK(seed == 0x55 && string.Length == length &&
            string.MaximumLength == sizeof(bytes) && string.Buffer == (PWSTR)bytes);
        for (i = 0; i < length; ++i) CHECK(bytes[i] == encoded[i]);
        for (i = length; i < sizeof(bytes); ++i) CHECK(bytes[i] == plain[i]);
        RtlRunDecodeUnicodeString(seed, &string);
        CHECK(!memcmp(bytes, plain, sizeof(bytes)));
    }
    seed = 0;
    RtlRunEncodeUnicodeString(&seed, &string);
    CHECK(seed != 0);
    RtlRunDecodeUnicodeString(seed, &string);
    CHECK(!memcmp(bytes, plain, sizeof(bytes)));
}
static void mnemonic_prefix_contract(void)
{
    WCHAR copy[32];
    LONG result;
    result = GetPrefixCount(L"&Open && Close", 14, copy, 31);
    CHECK(LOWORD(result) == 0 && HIWORD(result) == 2);
    CHECK(!wcscmp(copy, L"Open & Close"));
    CHECK(GetPrefixCount(L"&Open && Close", 14, NULL, 0) == result);
    result = GetPrefixCount(L"A&&B", 4, copy, 31);
    CHECK(LOWORD(result) == 0xffff && HIWORD(result) == 1);
    CHECK(!wcscmp(copy, L"A&B"));
    result = GetPrefixCount(L"plain", 5, copy, 31);
    CHECK(LOWORD(result) == 0xffff && HIWORD(result) == 0);
    CHECK(!wcscmp(copy, L"plain"));
    copy[0] = copy[1] = copy[2] = L'!';
    result = GetPrefixCount(L"abc", 3, copy, 1);
    CHECK(HIWORD(result) == 0 && copy[0] == L'a');
    CHECK(copy[1] == 0 && copy[2] == L'!'); /* capacity excludes terminator */
    copy[0] = copy[1] = L'!';
    GetPrefixCount(L"abc", 3, copy, 0);
    CHECK(copy[0] == 0 && copy[1] == L'!');
    result = GetPrefixCount(L"&", 1, copy, 31);
    CHECK(LOWORD(result) == 0 && HIWORD(result) == 1 && copy[0] == 0);
}
static void mnemonic_extent_contract(void)
{
    static const int lengths[] = {0, 1, 254, 255, 256, 1024};
    WCHAR input[1026], expected[1026];
    SIZE actual, native;
    HDC dc = CreateCompatibleDC(NULL);
    unsigned i, mode;
    int j, count;
    CHECK(dc != NULL);
    if (!dc) return;
    for (i = 0; i < ARRAYSIZE(lengths); ++i) {
        for (mode = 0; mode < 3; ++mode) {
            count = lengths[i];
            for (j = 0; j < count; ++j) input[j] = expected[j] = L'W';
            input[count] = expected[count] = 0;
            if (mode && count) {
                input[0] = L'&';
                if (mode == 2 && count > 1) {
                    input[1] = L'&'; expected[0] = L'&';
                }
                expected[count - 1] = 0;
            }
            CHECK(GetTextExtentPointW(dc, expected,
                count - (mode && count ? 1 : 0), &native));
            CHECK(PSMGetTextExtent(dc, input, count, &actual));
            CHECK(actual.cx == native.cx && actual.cy == native.cy);
        }
    }
    /* Original wrapper ignores GDI failure; it does not zero SIZE or
     * synthesize ERROR_INVALID_PARAMETER. Match the real GDI output. */
    actual.cx = actual.cy = native.cx = native.cy = 99;
    GetTextExtentPointW(dc, L"x", -1, &native);
    CHECK(PSMGetTextExtent(dc, L"x", -1, &actual));
    CHECK(actual.cx == native.cx && actual.cy == native.cy);
    CHECK(DeleteDC(dc));
}
#ifndef WM_SYSTIMER
#define WM_SYSTIMER 0x0118
#endif
static UINT ansi_calls, wide_calls, replacement_calls, set_text_messages;
static UINT style_notifications, ordinary_ticks, system_ticks;
static LRESULT CALLBACK ansi_target(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    (void)window; (void)wp;
    if (message == WM_APP + 17)
        return wp == 73 && lp == 91 ? 202 : 0;
    if (message == WM_SETTEXT) {
        ++ansi_calls;
        return lp && !strcmp((LPCSTR)lp, "edit conversion") ? 102 : 0;
    }
    return 0;
}

static LRESULT CALLBACK wide_target(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    (void)window; (void)wp;
    if (message == WM_APP + 17)
        return wp == 73 && lp == 91 ? 201 : 0;
    if (message == WM_SETTEXT) {
        ++wide_calls;
        return lp && !wcscmp((LPCWSTR)lp, L"edit conversion") ? 101 : 0;
    }
    return 0;
}

static LRESULT CALLBACK replacement_target(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    ++replacement_calls;
    return DefWindowProcA(window, message, wp, lp);
}

static void check_stored_text(HWND window)
{
    LARGE_STRING text = {0};
    WCHAR wide[] = {L'A', 0x4e2d, 0, L'X', 0};
    CHAR narrow[] = { 'A', 'B', 0, 'X', 0 };
    WCHAR result[8];
    UINT before = set_text_messages;
    text.Length = 4;
    text.MaximumLength = 3 * sizeof(WCHAR);
    text.Buffer = wide;
    CHECK(wow_edit_native_NtUserDefSetText(window, &text));
    CHECK(GetWindowTextW(window, result, 8) == 2 &&
        result[0] == L'A' && result[1] == 0x4e2d && !result[2]);
    text.Length = 2;
    text.MaximumLength = 3;
    text.bAnsi = TRUE;
    text.Buffer = narrow;
    CHECK(wow_edit_native_NtUserDefSetText(window, &text));
    CHECK(GetWindowTextW(window, result, 8) == 2 &&
        !wcscmp(result, L"AB"));
    CHECK(wow_edit_native_NtUserDefSetText(window, NULL));
    CHECK(GetWindowTextW(window, result, 8) == 0 && !result[0]);
    CHECK(set_text_messages == before);
    CHECK(!wow_edit_native_NtUserDefSetText(NULL, &text));
}

static void check_saved_cpd(HWND peer, HINSTANCE instance, LPCWSTR class_name)
{
    HWND source = CreateWindowExW(0, class_name, L"", 0,
        0, 0, 8, 8, NULL, NULL, instance, NULL);
    DWORD to_wide, to_ansi;
    LONG previous;
    UINT before;
    CHECK(source != NULL);
    if (!source) return;
    to_wide = wow_edit_native_NtUserGetCPD(source, CPD_WND | CPD_ANSI_TO_UNICODE, (DWORD)wide_target);
    to_ansi = wow_edit_native_NtUserGetCPD(source, CPD_WND | CPD_UNICODE_TO_ANSI, (DWORD)ansi_target);
    CHECK(to_wide && to_ansi);
    /* Original class-owned CPDs keep their destination, not the current
     * HWND procedure. Both public entry points describe INPUT encoding;
     * the token describes TARGET encoding (clmsg.c / kernel/server.c). */
    SetLastError(0);
    previous = SetWindowLongA(source, GWL_WNDPROC, (LONG)replacement_target);
    CHECK(previous != 0);
    if (previous && to_wide && to_ansi) {
        before = replacement_calls;
        CHECK(CallWindowProcA((WNDPROC)to_wide,
            source, WM_SETTEXT, 0, (LPARAM)"edit conversion") == 101);
        CHECK(CallWindowProcW((WNDPROC)to_wide,
            source, WM_SETTEXT, 0, (LPARAM)L"edit conversion") == 101);
        CHECK(CallWindowProcA((WNDPROC)to_ansi,
            source, WM_SETTEXT, 0, (LPARAM)"edit conversion") == 102);
        CHECK(CallWindowProcW((WNDPROC)to_ansi,
            source, WM_SETTEXT, 0, (LPARAM)L"edit conversion") == 102);
        CHECK(replacement_calls == before);
        CHECK(SetWindowLongA(source, GWL_WNDPROC,
            previous) == (LONG)replacement_target);
    }
    CHECK(DestroyWindow(source));
    /* Keep peer and its class alive. Never invoke a stale HWND or test a
     * token after class destruction. Non-string messages pass unchanged. */
    if (to_wide && to_ansi) {
        CHECK(CallWindowProcA((WNDPROC)to_wide,
            peer, WM_SETTEXT, 0, (LPARAM)"edit conversion") == 101);
        CHECK(CallWindowProcW((WNDPROC)to_ansi,
            peer, WM_SETTEXT, 0, (LPARAM)L"edit conversion") == 102);
        CHECK(CallWindowProcW((WNDPROC)to_wide,
            peer, WM_APP + 17, 73, 91) == 201);
        CHECK(CallWindowProcA((WNDPROC)to_ansi,
            peer, WM_APP + 17, 73, 91) == 202);
    }
}

static void check_window_state(HWND window)
{
    /* Original user.h flag encoding, independently traced through the
     * installed native EDIT callers; no native WND address is used. */
    static const struct { UINT flag; DWORD style; int index; } flags[] = {
        {0x0e80, WS_BORDER, GWL_STYLE}, {0x0e10, WS_HSCROLL, GWL_STYLE},
        {0x0d08, ES_READONLY, GWL_STYLE}, {0x0c20, ES_PASSWORD, GWL_STYLE},
        {0x0d02, CBS_HASSTRINGS, GWL_STYLE},
        {0x0eb0, WS_BORDER | WS_VSCROLL | WS_HSCROLL, GWL_STYLE},
        {0x0903, WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE, GWL_EXSTYLE}
    };
    UINT index, notifications = style_notifications;
    for (index = 0; index < ARRAYSIZE(flags); ++index) {
        DWORD before = (DWORD)GetWindowLongA(window, flags[index].index);
        wow_edit_native_NtUserSetWindowState(window, flags[index].flag);
        CHECK((DWORD)GetWindowLongA(window, flags[index].index) ==
            (before | flags[index].style));
        wow_edit_native_NtUserClearWindowState(window, flags[index].flag);
        CHECK((DWORD)GetWindowLongA(window, flags[index].index) ==
            (before & ~flags[index].style));
        if (before & flags[index].style) {
            UINT byte_index = HIBYTE(flags[index].flag) -
                (flags[index].index == GWL_STYLE ? 12 : 8);
            UINT restore = (flags[index].flag & 0xff00) |
                ((before >> (8 * byte_index)) & LOBYTE(flags[index].flag));
            wow_edit_native_NtUserSetWindowState(window, restore);
        }
        CHECK((DWORD)GetWindowLongA(window,
            flags[index].index) == before);
    }
    {
        DWORD before = (DWORD)GetWindowLongA(window, GWL_STYLE);
        wow_edit_native_NtUserAlterWindowStyle(window, WS_VSCROLL | WS_HSCROLL,
            WS_VSCROLL);
        CHECK((DWORD)GetWindowLongA(window, GWL_STYLE) ==
            ((before & ~(WS_VSCROLL | WS_HSCROLL)) | WS_VSCROLL));
        wow_edit_native_NtUserAlterWindowStyle(window, WS_VSCROLL, 0);
        CHECK((DWORD)GetWindowLongA(window, GWL_STYLE) ==
            (before & ~(WS_VSCROLL | WS_HSCROLL)));
        wow_edit_native_NtUserAlterWindowStyle(window, WS_VSCROLL | WS_HSCROLL,
            WS_HSCROLL);
        CHECK((DWORD)GetWindowLongA(window, GWL_STYLE) ==
            ((before & ~(WS_VSCROLL | WS_HSCROLL)) | WS_HSCROLL));
        wow_edit_native_NtUserAlterWindowStyle(window, WS_VSCROLL | WS_HSCROLL,
            before);
        CHECK((DWORD)GetWindowLongA(window, GWL_STYLE) == before);
    }
    CHECK(style_notifications == notifications);
}

static void pump(DWORD duration)
{
    ULONGLONG end = GetTickCount64() + duration;
    MSG message;
    do {
        while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE))
            DispatchMessageA(&message);
        if (GetTickCount64() >= end) break;
        MsgWaitForMultipleObjectsEx(0, NULL, 10, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    } while (TRUE);
}

static LRESULT CALLBACK direct_edit_proc(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    if (message == WM_SETTEXT) ++set_text_messages;
    if (message == WM_STYLECHANGING || message == WM_STYLECHANGED)
        ++style_notifications;
    if (message == WM_TIMER && wp == 73) { ++ordinary_ticks; return 0; }
    if (message == WM_SYSTIMER && wp == 73) { ++system_ticks; return 0; }
    return DefWindowProcW(window, message, wp, lp);
}

static void direct_edit_timers(HWND window)
{
    UINT before;
    CHECK(!wow_edit_native_NtUserSetSystemTimer(window, 73, 10, direct_edit_proc));
    CHECK(GetLastError() == ERROR_NOT_SUPPORTED);
    CHECK(SetTimer(window, 73, 10, NULL) == 73);
    CHECK(wow_edit_native_NtUserSetSystemTimer(window, 73, 10, NULL) == 73);
    pump(300);
    CHECK(ordinary_ticks > 0 && system_ticks > 0);
    CHECK(wow_edit_native_NtUserKillSystemTimer(window, 73));
    pump(50); /* Drain any notification already queued at cancellation. */
    system_ticks = 0;
    before = ordinary_ticks;
    pump(150);
    CHECK(!system_ticks && ordinary_ticks > before);
    CHECK(KillTimer(window, 73));
}

static void direct_edit_text_and_cpd(void)
{
    WNDCLASSW registration = {0};
    HWND window;
    registration.hInstance = GetModuleHandleW(NULL);
    registration.lpfnWndProc = direct_edit_proc;
    registration.lpszClassName = L"Ntvdm.Edit.TextAndCpd";
    CHECK(RegisterClassW(&registration));
    window = CreateWindowExW(0, registration.lpszClassName, L"", 0,
        0, 0, 8, 8, NULL, NULL, registration.hInstance, NULL);
    CHECK(window != NULL);
    if (window) {
        check_stored_text(window);
        check_saved_cpd(window, registration.hInstance, registration.lpszClassName);
        check_window_state(window);
        direct_edit_timers(window);
        CHECK(DestroyWindow(window));
    }
    CHECK(UnregisterClassW(registration.lpszClassName, registration.hInstance));
}

int main(void)
{
    WCHAR source[] = L"ab*cd";
    WCHAR out[8];
    LARGE_UNICODE_STRING text;
    LARGE_ANSI_STRING ansi;
    const char ansi_source[] = "ab\x81\x40";
    RtlInitLargeAnsiString(&ansi, ansi_source, (UINT)-1);
    CHECK(ansi.Buffer == ansi_source && ansi.Length == 4 &&
        ansi.MaximumLength == 5 && ansi.bAnsi);
    /* Count bytes, do not decode DBCS or allocate another text buffer. */
    RtlInitLargeAnsiString(&ansi, ansi_source, 3);
    CHECK(ansi.Length == 3 && ansi.MaximumLength == 3 && ansi.bAnsi);
    RtlInitLargeAnsiString(&ansi, ansi_source, 0);
    CHECK(ansi.Buffer == ansi_source && !ansi.Length && !ansi.MaximumLength);
    RtlInitLargeAnsiString(&ansi, "", (UINT)-1);
    CHECK(ansi.Buffer && !ansi.Length && ansi.MaximumLength == 1 && ansi.bAnsi);
    RtlInitLargeAnsiString(&ansi, NULL, (UINT)-1);
    CHECK(!ansi.Buffer && !ansi.Length && !ansi.MaximumLength && ansi.bAnsi);
    expected_version_contract();
    password_transform_boundary();
    descriptor_contract();
    direct_edit_text_and_cpd();
    counted_conversion_contract();
    layout_codepage_contract();
    message_character_contract();
    mnemonic_prefix_contract();
    mnemonic_extent_contract();
    RtlInitLargeUnicodeString(&text, source, (UINT)-1);
    CHECK(text.Buffer == source && text.Length == 10 && text.MaximumLength == 12 && !text.bAnsi);
    CHECK(FindCharPosition(source, L'*') == 2);
    CHECK(FindCharPosition(source, L'?') == 5);
    CHECK(FindCharPosition(source, 0) == 5);
    CHECK(TextCopy(&text, out, 8) == 5 && !wcscmp(out, source));
    out[3] = L'!';
    CHECK(TextCopy(&text, out, 3) == 2 && !wcscmp(out, L"ab") && out[3] == L'!');
    out[0] = L'!';
    CHECK(TextCopy(&text, out, 0) == 0 && out[0] == L'!');
    CHECK(TextCopy(&text, out, 1) == 0 && out[0] == 0);
    /* The original initializer limit is bytes, including odd limits;
     * do not substitute a character-count or USHORT-limited helper. */
    RtlInitLargeUnicodeString(&text, source, 3);
    CHECK(text.Length == 3 && text.MaximumLength == 3);
    CHECK(TextCopy(&text, out, 8) == 1 && !wcscmp(out, L"a"));
    RtlInitLargeUnicodeString(&text, NULL, (UINT)-1);
    CHECK(!text.Buffer && !text.Length && !text.MaximumLength && !text.bAnsi);
    out[0] = L'!';
    CHECK(wcsncpycch(out, source, 0) == 0 && out[0] == L'!');
    out[2] = L'!';
    CHECK(wcsncpycch(out, source, 2) == 2 && out[0] == L'a' && out[1] == L'b' && out[2] == L'!');
    out[6] = L'!';
    CHECK(wcsncpycch(out, source, 8) == 6 && !wcscmp(out, source) && out[6] == L'!');
    if (!failures) puts("WOW_CONTROL_STRING_OK");
    return failures ? 1 : 0;
}
