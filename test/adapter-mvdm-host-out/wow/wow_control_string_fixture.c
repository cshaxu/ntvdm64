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
