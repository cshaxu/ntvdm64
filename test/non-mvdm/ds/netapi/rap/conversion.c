/* Exercise the x86 product RAP boundary without live network operations. */
#include <windows.h>
#include <lm.h>
#include <lmsvc.h>
#include <rap.h>
#include <remdef.h>
#include <stdio.h>
#include <string.h>

static unsigned checks, failures;
#define CHECK(x)                                                                                             \
    do                                                                                                       \
    {                                                                                                        \
        ++checks;                                                                                            \
        if (!(x))                                                                                            \
        {                                                                                                    \
            ++failures;                                                                                      \
            printf("FAIL line %u: %s\n", (unsigned)__LINE__, #x);                                            \
        }                                                                                                    \
    } while (0)

static DWORD offset(const BYTE *value)
{
    DWORD result;
    memcpy(&result, value, sizeof(result));
    return result;
}

static void use_roundtrip(void)
{
    USE_INFO_1 use = {L"X:", L"\\\\srv\\\x4e2d", NULL, 0x10002, 0xffffffff, 3, 7}, native;
    BYTE storage[129], *wire = storage + 1, *end;
    char expected[64];
    DWORD bytes =
        WideCharToMultiByte(CP_OEMCP, 0, use.ui1_remote, -1, expected, sizeof(expected), NULL, NULL);
    DWORD required = 0;
    WCHAR buffer[128];
    CHECK(bytes > 0);
    CHECK(RapStructureSize(REM16_use_info_1, Response, FALSE) == 26);
    CHECK(RapStructureSize(REM32_use_info_1, Response, TRUE) == sizeof(use));
    CHECK(RapLastPointerOffset(REM16_use_info_1, Response, FALSE) == 14);
    for (DWORD capacity = 25 + bytes; capacity <= 26 + bytes; ++capacity)
    {
        end = wire + capacity;
        required = 0;
        memset(storage, 0xa5, sizeof(storage));
        CHECK(!RapConvertSingleEntry((BYTE *)&use, REM32_use_info_1, FALSE, wire, wire, REM16_use_info_1,
                                     TRUE, &end, &required, Response, NativeToRap));
        CHECK(storage[0] == 0xa5 && wire[capacity] == 0xa5);
        CHECK(required == 26 + bytes && !strcmp((char *)wire, "X:") && wire[8] == 0);
        CHECK(offset(wire + 14) == 0 && offset(wire + 18) == 0xffff0002 && offset(wire + 22) == 0x00070003);
        if (capacity < required)
            CHECK(!offset(wire + 10) && end == wire + capacity);
        else
            CHECK(offset(wire + 10) == 26 && end == wire + 26 && !memcmp(end, expected, bytes));
    }

    DWORD needed = 0;
    CHECK(!RapConvertSingleEntry(wire, REM16_use_info_1, TRUE, NULL, NULL, REM32_use_info_1, FALSE, NULL,
                                 &needed, Response, RapToNative));
    CHECK(needed == sizeof(native) + (bytes + 3) * sizeof(WCHAR));
    required = 0;
    end = (BYTE *)buffer + needed;
    CHECK(!RapConvertSingleEntry(wire, REM16_use_info_1, TRUE, (BYTE *)buffer, (BYTE *)buffer,
                                 REM32_use_info_1, FALSE, &end, &required, Response, RapToNative));
    memcpy(&native, buffer, sizeof(native));
    WCHAR share[64];
    CHECK(MultiByteToWideChar(CP_OEMCP, 0, expected, -1, share, ARRAYSIZE(share)) > 0);
    CHECK(required == needed && end == (BYTE *)buffer + sizeof(native));
    CHECK(!wcscmp(native.ui1_local, L"X:") && !wcscmp(native.ui1_remote, share) && !native.ui1_password);
    CHECK(native.ui1_asg_type == 0xffff && native.ui1_status == 2 && native.ui1_refcount == 3 &&
          native.ui1_usecount == 7);
}

/* XsNetUseAdd canonicalizes the descriptor. The packed pointer fields
 * indicate presence only, and null fields consume no string bytes. */
static void use_optional_fields(void)
{
    for (unsigned mask = 0; mask < 4; ++mask)
    {
        BYTE wire[32] = {0};
        WCHAR buffer[64];
        BYTE *end = (BYTE *)(buffer + ARRAYSIZE(buffer));
        DWORD required = 0;
        USE_INFO_1 native;
        wire[10] = mask & 1;
        wire[14] = mask & 2;
        if (wire[10]) memcpy(wire + 26, "A", 2);
        if (wire[14]) memcpy(wire + (wire[10] ? 28 : 26), "B", 2);
        CHECK(!RapConvertSingleEntry(wire, REM16_use_info_1, TRUE, (BYTE *)buffer, (BYTE *)buffer,
                                     REM32_use_info_1, FALSE, &end, &required, Response, RapToNative));
        memcpy(&native, buffer, sizeof(native));
        CHECK(native.ui1_local && !native.ui1_local[0]);
        CHECK(wire[10] ? native.ui1_remote && !wcscmp(native.ui1_remote, L"A") : !native.ui1_remote);
        CHECK(wire[14] ? native.ui1_password && !wcscmp(native.ui1_password, L"B") : !native.ui1_password);
    }
}

int main(void)
{
    BYTE data[100], *end = data + sizeof(data);
    DWORD required = 0;
    SERVICE_INFO_2 svc = {L"ABC", 0x10003, 0x12345678, 0x20007, L"text", 0, NULL};
    use_roundtrip();
    use_optional_fields();
    CHECK(RapStructureSize(REM16_wksta_info_0, Response, FALSE) == 82);
    CHECK(RapStructureSize(REM16_wksta_info_1, Response, FALSE) == 92);
    CHECK(RapStructureSize(REM16_wksta_info_10, Response, FALSE) == 22);
    CHECK(RapLastPointerOffset(REM16_wksta_info_0, Response, FALSE) == 76);
    CHECK(RapLastPointerOffset(REM16_wksta_info_1, Response, FALSE) == 86);
    CHECK(RapLastPointerOffset(REM16_wksta_info_10, Response, FALSE) == 18);
    CHECK(RapLastPointerOffset(REM16_service_info_2, Response, FALSE) == NO_POINTER_IN_STRUCTURE);
    CHECK(RapStructureSize(REM32_use_info_0, Response, TRUE) == sizeof(USE_INFO_0));
    CHECK(RapStructureSize(REM16_use_info_0, Response, FALSE) == 14);
    CHECK(!RapConvertSingleEntry((BYTE *)&svc, REM32_service_info_2, FALSE, data, data, REM16_service_info_2,
                                 TRUE, &end, &required, Response, NativeToRap));
    CHECK(required == 88 && !strcmp((char *)data, "ABC") && !strcmp((char *)data + 24, "text"));
    CHECK(data[16] == 3 && offset(data + 18) == svc.svci2_code && data[22] == 7);
    svc.svci2_name = L"0123456789abcdef";
    CHECK(RapConvertSingleEntry((BYTE *)&svc, REM32_service_info_2, FALSE, data, data, REM16_service_info_2,
                                TRUE, &end, &required, Response, NativeToRap) == ERROR_INVALID_PARAMETER);
    CHECK(RapConvertSingleEntry(NULL, REM32_service_info_2, FALSE, NULL, NULL, REM16_service_info_2, TRUE,
                                NULL, &required, Response, NativeToRap) == ERROR_INVALID_PARAMETER);
    CHECK(RapConvertSingleEntry(data, REM32_service_info_2, FALSE, NULL, NULL, REM16_service_info_2, TRUE,
                                NULL, &required, Response,
                                (RAP_CONVERSION_MODE)99) == ERROR_INVALID_PARAMETER);
    printf("RAP product objects: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}
