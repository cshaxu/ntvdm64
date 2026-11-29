#define WIN32_NO_STATUS
#include <windows.h>
#include <winternl.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#include <stdio.h>
#include <string.h>
NTSTATUS NTAPI RtlUnicodeStringToCountedOemString(PANSI_STRING, PCUNICODE_STRING, BOOLEAN);
NTSTATUS NTAPI RtlUnicodeStringToOemString(PANSI_STRING, PCUNICODE_STRING, BOOLEAN);
#define REQUIRE(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)
int main(void)
{
    WCHAR text[] = { 0xe9, 0 }, bad[] = { 0xd800, 0 };
    UNICODE_STRING source = { 2, sizeof(text), text };
    char buffer[8], expected[8];
    ANSI_STRING output = { 0, sizeof(buffer), buffer };
    int length = WideCharToMultiByte(CP_OEMCP, 0, text, 1, expected, sizeof(expected), NULL, NULL);
    REQUIRE(length > 0);
    memset(buffer, 0x55, sizeof(buffer));
    output.MaximumLength = (USHORT)length;
    REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == 0);
    REQUIRE(output.Length == length && output.MaximumLength == length);
    REQUIRE(!memcmp(buffer, expected, length) && buffer[length] == 0x55);
    output.MaximumLength = (USHORT)(length - 1);
    memset(buffer, 0x55, sizeof(buffer));
    REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == STATUS_BUFFER_OVERFLOW);
    REQUIRE(output.Length == length && buffer[0] == 0x55);
    output.Buffer = NULL; output.MaximumLength = 0;
    REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, TRUE) == 0);
    REQUIRE(output.Length == length && output.MaximumLength == length && !memcmp(output.Buffer, expected, length));
    RtlFreeAnsiString(&output);
    output.Buffer = buffer; output.MaximumLength = sizeof(buffer);
    source.Length = 0;
    REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == 0);
    REQUIRE(!output.Buffer && !output.Length && !output.MaximumLength);
    source.Length = 2; output.Buffer = buffer; output.MaximumLength = sizeof(buffer);
    memset(buffer, 0x55, sizeof(buffer));
    REQUIRE(RtlUnicodeStringToOemString(&output, &source, FALSE) == 0);
    REQUIRE(output.Length == length && !memcmp(buffer, expected, length) && buffer[length] == 0);
    source.Length = 1;
    REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == STATUS_INVALID_PARAMETER);
    source.Length = 2; source.Buffer = bad;
    if (GetOEMCP() != CP_UTF8) {
        REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == STATUS_UNMAPPABLE_CHARACTER);
        output.Buffer = NULL; output.MaximumLength = 0;
        REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, TRUE) == STATUS_UNMAPPABLE_CHARACTER);
        REQUIRE(output.Buffer == NULL);
    }
    puts("PASS counted OEM bytes, exact fit, overflow, allocation, empty input, terminator distinction and conversion errors");
    return 0;
}
