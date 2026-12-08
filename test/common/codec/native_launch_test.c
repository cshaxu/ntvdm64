#include "common/codec/native_launch.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#define CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); return 1; } \
} while (0)

int main(void)
{
    static const WCHAR environment[] = L"ONE=first\0TWO=second\0";
    run16_native_start start = {0};
    run16_native_launch_packet header;
    BYTE *payload = NULL;
    DWORD bytes = 0;
    WCHAR *view[4];

    start.command = L"app.exe \"two words\"";
    start.directory = L"C:\\Example";
    start.environment = environment;
    start.standard[1] = (HANDLE)(ULONG_PTR)0x1234;
    start.capabilities[0] = (HANDLE)(ULONG_PTR)0x4321;
    start.console_mask = 5;
    CHECK(run16_native_launch_pack(&start, &payload, &bytes) == ERROR_SUCCESS);
    CHECK(run16_native_launch_unpack(payload, bytes, &header, view) == ERROR_SUCCESS);
    CHECK(!view[0][0] && !wcscmp(view[1], start.command) && !wcscmp(view[2], start.directory));
    CHECK(header.characters[3] == ARRAYSIZE(environment));
    CHECK(!memcmp(view[3], environment, sizeof(environment)));
    CHECK(header.standard[0] == 0 && header.standard[1] == 0x1234);
    CHECK(header.capabilities[0] == 0x4321 && header.capabilities[1] == 0 && header.console_mask == 5);
    CHECK(run16_native_launch_unpack(payload, bytes - (DWORD)sizeof(WCHAR), &header, view) == ERROR_INVALID_DATA);
    CHECK(HeapFree(GetProcessHeap(), 0, payload));

    start.application = L"C:\\Example\\app.exe";
    start.environment = L"";
    CHECK(run16_native_launch_pack(&start, &payload, &bytes) == ERROR_SUCCESS);
    CHECK(run16_native_launch_unpack(payload, bytes, &header, view) == ERROR_SUCCESS);
    CHECK(!wcscmp(view[0], start.application));
    CHECK(header.characters[3] == 2 && !view[3][0] && !view[3][1]);
    CHECK(HeapFree(GetProcessHeap(), 0, payload));

    start.console_mask = 8;
    CHECK(run16_native_launch_pack(&start, &payload, &bytes) == ERROR_INVALID_PARAMETER);
    CHECK(!payload && !bytes);
    start.console_mask = 0;
    start.command = L"";
    CHECK(run16_native_launch_pack(&start, &payload, &bytes) == ERROR_INVALID_PARAMETER);
    CHECK(!payload && !bytes);
    start.command = L"app.exe";
    start.directory = NULL;
    CHECK(run16_native_launch_pack(&start, &payload, &bytes) == ERROR_INVALID_PARAMETER);
    CHECK(!payload && !bytes);
    puts("PASS native launch codec round-trip, empty environment and input boundaries");
    return 0;
}
