/* Drive the real XactSrv handlers with deterministic NetAPI results. */
#include "conversion_fixture_binding.h"
#include <remdef.h>
#include <remtypes.h>
#include <lmsvc.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

static unsigned checks, failures, calls, frees;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; \
    printf("FAIL line %u: %s\n", (unsigned)__LINE__, #x); } } while (0)

static USE_INFO_0 use0 = {L"X:", L"\\\\srv\\\x4e2d"};
static USE_INFO_1 use1 = {L"X:", L"\\\\srv\\\x4e2d", NULL, 0x10002, 0xffffffff, 3, 7};
static SERVICE_INFO_2 service = {L"ABC", 0x10003, 0x12345678, 0x20007, L"text", 0, NULL};
static WKSTA_INFO_100 wk100 = {500, L"HOST", L"GROUP", 6, 1};
static WKSTA_INFO_101 wk101 = {500, L"HOST", L"GROUP", 6, 1, NULL};
static WKSTA_INFO_502 wk502;
static unsigned fields;

static DWORD offset(const BYTE *value)
{
    DWORD result;
    memcpy(&result, value, sizeof(result));
    return result;
}

NET_API_STATUS WINAPI fixture_net_free(LPVOID p)
{
    CHECK(p == &use0 || p == &use1 || p == &service || p == &wk100 || p == &wk101 || p == &wk502);
    ++frees;
    return 0;
}

NET_API_STATUS WINAPI fixture_use_get(LPCWSTR server, LPCWSTR name, DWORD level, LPBYTE *out)
{
    CHECK(!server && !wcscmp(name, L"X:") && level <= 1);
    ++calls;
    *out = level ? (LPBYTE)&use1 : (LPBYTE)&use0;
    return 0;
}

NET_API_STATUS WINAPI fixture_use_add(LPCWSTR server, DWORD level, LPBYTE data, LPDWORD error)
{
    USE_INFO_1 *p = (USE_INFO_1 *)data;
    ++calls;
    CHECK(!server && level == 1 && !error);
    if (fields == 4) {
        CHECK(!wcscmp(p->ui1_local, L"X:") && !wcscmp(p->ui1_remote, use1.ui1_remote));
        CHECK(!p->ui1_password && p->ui1_status == 2 && p->ui1_asg_type == MAXDWORD);
        CHECK(p->ui1_refcount == 3 && p->ui1_usecount == 7);
    } else {
        CHECK(p->ui1_local && !*p->ui1_local);
        CHECK(fields & 1 ? p->ui1_remote && !wcscmp(p->ui1_remote, L"A") : !p->ui1_remote);
        CHECK(fields & 2 ? p->ui1_password && !wcscmp(p->ui1_password, L"B") : !p->ui1_password);
    }
    return 0;
}

static void add(BYTE *wire, WORD capacity, WORD status)
{
    XS_PARAMETER_HEADER h = {0};
    XS_NET_USE_ADD p = {0};
    char descriptor[] = REM16_use_info_1;
    if (!offset(wire + 14)) descriptor[4] = REM_NULL_PTR;
    calls = 0;
    p.Level = 1;
    p.Buffer = wire;
    p.BufLen = capacity;
    CHECK(!XsNetUseAdd(&h, &p, descriptor, NULL));
    CHECK(h.Status == status && calls == (status == 0));
}

static void use_roundtrip(WORD level)
{
    /* The fixture selects CP932 in the same conversion object as enumeration. */
    static const char remote[] = "\\\\srv\\\x92\x86";
    BYTE storage[160], *wire = storage + 1;
    WORD fixed = level ? 26 : 14, needed = (WORD)(fixed + sizeof(remote));
    WORD limits[] = {fixed - 1, fixed, needed + 100, needed + 101, needed - 1, needed};
    for (unsigned i = 0; i < ARRAYSIZE(limits); ++i) {
        WORD capacity = limits[i];
        WORD gap = !level && capacity > needed + 100 ? capacity - needed : 0;
        XS_PARAMETER_HEADER h = {0};
        XS_NET_USE_GET_INFO p = {0};
        p.UseName = "X:";
        p.Level = level;
        p.Buffer = wire;
        p.BufLen = capacity;
        calls = frees = 0;
        memset(storage, 0xa5, sizeof(storage));
        CHECK(!XsNetUseGetInfo(&h, &p, level ? REM16_use_info_1 : REM16_use_info_0, NULL));
        CHECK(calls == 1 && frees == 1 && h.Converter == gap);
        CHECK(storage[0] == 0xa5 && wire[capacity] == 0xa5);
        CHECK(p.TotalAvail == needed);
        if (capacity < fixed) {
            CHECK(h.Status == NERR_BufTooSmall && !p.BufLen && wire[0] == 0xa5);
            continue;
        }
        CHECK(h.Status == (capacity < needed ? ERROR_MORE_DATA : 0));
        CHECK(p.BufLen == capacity - gap);
        CHECK(!memcmp(wire, "X:", 3) && wire[8] == 0);
        if (level) {
            CHECK(!offset(wire + 14) && offset(wire + 18) == 0xffff0002);
            CHECK(offset(wire + 22) == 0x00070003);
        }
        if (capacity < needed) CHECK(!offset(wire + 10));
        else {
            DWORD start = capacity - sizeof(remote);
            CHECK(offset(wire + 10) == start && !memcmp(wire + start - gap, remote, sizeof(remote)));
        }
    }
    if (level) {
        fields = 4;
        add(wire, 25, NERR_BufTooSmall);
        add(wire, needed - 1, NERR_InternalError);
        add(wire, needed, 0);
    }
}

static void use_optional_fields(void)
{
    /* Packed offsets indicate presence. Absent fields consume no bytes. */
    for (fields = 0; fields < 4; ++fields) {
        BYTE wire[30] = {0};
        WORD size = 26;
        wire[10] = fields & 1;
        wire[14] = fields & 2;
        if (wire[10]) { memcpy(wire + size, "A", 2); size += 2; }
        if (wire[14]) { memcpy(wire + size, "B", 2); size += 2; }
        add(wire, size, 0);
    }
}

NET_API_STATUS WINAPI fixture_service_control(LPCWSTR server, LPCWSTR name, DWORD op, DWORD arg, LPBYTE *out)
{
    ++calls;
    CHECK(!server && !wcscmp(name, L"ABC") && op == 1 && arg == 2);
    *out = (LPBYTE)&service;
    return 0;
}

static void service_control(void)
{
    const WORD capacity = 100;
    BYTE storage[102], *wire = storage + 1;
    XS_PARAMETER_HEADER h = {0};
    XS_NET_SERVICE_CONTROL p = {0};
    memset(storage, 0xa5, sizeof(storage));
    p.Service = "ABC";
    p.OpCode = 0x101;
    p.Arg = 0x202;
    p.Buffer = wire;
    p.BufLen = capacity;
    calls = frees = 0;
    CHECK(!XsNetServiceControl(&h, &p, REM16_service_info_2, NULL));
    CHECK(calls == 1 && frees == 1 && !h.Status);
    CHECK(storage[0] == 0xa5 && wire[capacity] == 0xa5);
    CHECK(p.BufLen == 88 && wire[88] == 0xa5);
    CHECK(!memcmp(wire, "ABC", 4) && !memcmp(wire + 24, "text", 5));
    CHECK(wire[16] == 3 && offset(wire + 18) == service.svci2_code && wire[22] == 7);
}

NET_API_STATUS WINAPI fixture_wksta_get(LPCWSTR server, DWORD level, LPBYTE *out)
{
    ++calls;
    CHECK(!server && (level == 100 || level == 101 || level == 502));
    *out = level == 100 ? (LPBYTE)&wk100 : level == 101 ? (LPBYTE)&wk101 : (LPBYTE)&wk502;
    return 0;
}

static void workstation(WORD level, WORD fixed, WORD last)
{
    BYTE storage[512], *wire = storage + 1;
    WORD needed = 0;
    wk502.wki502_collection_time=0x12345678;
    wk502.wki502_maximum_collection_count=70000;
    wk502.wki502_sess_timeout=11;
    for (int step = 0; step < 3; ++step) {
        XS_PARAMETER_HEADER h = {0};
        XS_NET_WKSTA_GET_INFO p = {0};
        WORD capacity = step == 0 ? fixed - 1 : step == 1 ? needed - 1 : needed;
        if (capacity > sizeof(storage) - 2) { CHECK(FALSE); return; }
        p.Level = level;
        p.Buffer = wire;
        p.BufLen = capacity;
        calls = frees = 0;
        memset(storage, 0xa5, sizeof(storage));
        CHECK(!XsNetWkstaGetInfo(&h, &p, level == 10 ? REMSmb_wksta_info_10 :
              level ? REMSmb_wksta_info_1 : REMSmb_wksta_info_0, NULL));
        CHECK(calls == (level == 10 ? 1u : 2u) && frees == calls);
        CHECK(storage[0] == 0xa5 && wire[capacity] == 0xa5);
        if (!step) {
            needed = p.TotalAvail;
            CHECK(h.Status == NERR_BufTooSmall && !p.BufLen && needed > fixed);
            continue;
        }
        CHECK(h.Status == (step == 1 ? ERROR_MORE_DATA : 0));
        CHECK(!h.Converter && p.BufLen == capacity && p.TotalAvail == needed);
        CHECK(!memcmp(wire + (level == 10 ? 12 : 22), "\6\1", 2));
        if (level != 10) {
            CHECK(offset(wire + 30) == 0x12345678);
            CHECK(!memcmp(wire + 34, "\xff\xff", 2));
            CHECK(!memcmp(wire + 56, "\x0b\0", 2));
            CHECK(!memcmp(wire + 80, "\1\0", 2));
            if (level == 1) CHECK(!memcmp(wire + 90, "\x0e\0", 2));
        }
        if (step == 2) {
            DWORD computer = offset(wire + (level == 10 ? 0 : 10));
            DWORD group = offset(wire + (level == 10 ? 8 : 18));
            DWORD tail = offset(wire + last);
            CHECK(computer >= fixed && computer <= (DWORD)needed - 5 && !memcmp(wire + computer, "HOST", 5));
            CHECK(group == computer + 5 && group <= (DWORD)needed - 6 && !memcmp(wire + group, "GROUP", 6));
            /* XP XsBoolToDigit emits '1' for the zeroed opportunistic-locking flag. */
            CHECK(tail >= fixed && tail < needed && (level == 0 ? wire[tail] == '1' : !wire[tail]));
            CHECK(offset(wire + (level == 0 ? 6 : level == 1 ? 82 : 0)) == fixed);
        }
    }
}

static unsigned messages;
NET_API_STATUS WINAPI fixture_send(LPCWSTR server, LPCWSTR to, LPCWSTR from, LPBYTE data, DWORD size)
{
    const WCHAR expected[] = {0x4e2d, 0, L'A'};
    ++messages;
    CHECK(!server && !from && !wcscmp(to, L"HOST"));
    CHECK(size == sizeof(expected) && !memcmp(data, expected, sizeof(expected)));
    return ERROR_ACCESS_DENIED;
}

static void message_length(void)
{
    BYTE data[] = {0x92, 0x86, 0, 'A'};
    XS_PARAMETER_HEADER h = {0};
    XS_NET_MESSAGE_BUFFER_SEND p = {"HOST", data, sizeof(data)};
    CHECK(!XsNetMessageBufferSend(&h, &p, NULL, NULL));
    CHECK(messages == 1 && h.Status == ERROR_ACCESS_DENIED);
    p.BufLen = 0;
    CHECK(!XsNetMessageBufferSend(&h, &p, NULL, NULL));
    CHECK(messages == 1 && h.Status == NERR_NoRoom);
}

int main(void)
{
    message_length();
    use_roundtrip(0);
    use_roundtrip(1);
    use_optional_fields();
    service_control();
    workstation(0, 82, 76);
    workstation(1, 92, 86);
    workstation(10, 22, 18);
    printf("RAP product objects: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}
