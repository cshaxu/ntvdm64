#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "compat/include/wow_user_client_view_layout.h"
#include "compat/include/wow_multibyte.h"
VOID RtlInitLargeUnicodeString(PLARGE_UNICODE_STRING, LPCWSTR, UINT);
VOID RtlInitLargeAnsiString(PLARGE_ANSI_STRING, LPCSTR, UINT);
DWORD FindCharPosition(LPWSTR, WCHAR);
UINT TextCopy(PLARGE_UNICODE_STRING, LPWSTR, UINT);
DWORD wcsncpycch(LPWSTR, LPCWSTR, DWORD);
static int failures;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (0)
static void counted_conversion_contract(void)
{
    WCHAR buffer[8];
    char bytes[8];
    LPWSTR out = buffer;
    LPSTR ansi;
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

    out = buffer;
    CHECK(MBToWCSEx(65001, "abc", -1, &out, 8, FALSE) == 4 && buffer[3] == 0);
    CHECK(MBToWCSEx(CP_ACP, "abc", -1, &out, 2, FALSE) == 2 &&
        !wmemcmp(buffer, L"ab", 2));

    ansi = NULL;
    CHECK(WCSToMBEx(CP_ACP, L"abc", -1, &ansi, -1, TRUE) == 4);
    CHECK(ansi && !memcmp(ansi, "abc", 4));
    if (ansi) CHECK(LocalFree(ansi) == NULL);
    ansi = bytes;
    CHECK(WCSToMBEx(65001, L"abc", -1, &ansi, 8, FALSE) == 4 &&
        !memcmp(bytes, "abc", 4));
    CHECK(WCSToMBEx(CP_ACP, L"abc", -1, &ansi, 2, FALSE) == 2 &&
        !memcmp(bytes, "ab", 2));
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
    counted_conversion_contract();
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
    if (!failures) puts("WOW_ORIGINAL_LARGE_STRING_OK");
    return failures ? 1 : 0;
}
