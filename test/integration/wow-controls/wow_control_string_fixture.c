#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include <stdlib.h>
#include "wow_multibyte.h"
#include "wow_user_client_view_layout.h"
static int failures;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (0)
static void resource_names(void)
{
    static const char name[] = "AB\0XY";
    LPWSTR wide = NULL;
    LPSTR ansi = NULL;
    CHECK(MBToWCS(name, -1, &wide, -1, TRUE) == 3);
    if (wide) {
        CHECK(!wcscmp(wide, L"AB"));
        CHECK(WCSToMB(wide, -1, &ansi, -1, TRUE) == 3);
        if (ansi) {
            CHECK(!strcmp(ansi, name));
            CHECK(!LocalFree(ansi));
        }
        CHECK(!LocalFree(wide));
    }
    CHECK(!MBToWCS(NULL, -1, &wide, -1, TRUE));
    CHECK(!WCSToMB(NULL, -1, &ansi, -1, TRUE));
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
int main(void)
{
    password_transform_boundary();
    resource_names();
    if (!failures) puts("WOW_CONTROL_STRING_OK");
    return failures ? 1 : 0;
}
