/* Drive the real XactSrv handlers with deterministic NetAPI results. */
#include "conversion_fixture_binding.h"
#include <remdef.h>
#include <remtypes.h>
#include <lmsvc.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

static unsigned non_mvdm_rap_test_checks, non_mvdm_rap_test_failures, non_mvdm_rap_test_calls, non_mvdm_rap_test_frees;
#define NON_MVDM_RAP_TEST_CHECK(x) do { ++non_mvdm_rap_test_checks; if (!(x)) { ++non_mvdm_rap_test_failures; \
    printf("FAIL line %u: %s\n", (unsigned)__LINE__, #x); } } while (0)

static USE_INFO_0 non_mvdm_rap_test_use0 = {L"X:", L"\\\\srv\\\x4e2d"};
static USE_INFO_1 non_mvdm_rap_test_use1 = {L"X:", L"\\\\srv\\\x4e2d", NULL, 0x10002, 0xffffffff, 3, 7};
static SERVICE_INFO_2 non_mvdm_rap_test_service = {L"ABC", 0x10003, 0x12345678, 0x20007, L"text", 0, NULL};
static WKSTA_INFO_100 non_mvdm_rap_test_wk100 = {500, L"HOST", L"GROUP", 6, 1};
static WKSTA_INFO_101 non_mvdm_rap_test_wk101 = {500, L"HOST", L"GROUP", 6, 1, NULL};
static WKSTA_INFO_502 non_mvdm_rap_test_wk502;
static unsigned non_mvdm_rap_test_fields;

static DWORD non_mvdm_rap_test_offset(const BYTE *value)
{
    DWORD result;
    memcpy(&result, value, sizeof(result));
    return result;
}

NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_net_free(LPVOID p)
{
    NON_MVDM_RAP_TEST_CHECK(p == &non_mvdm_rap_test_use0 || p == &non_mvdm_rap_test_use1 || p == &non_mvdm_rap_test_service || p == &non_mvdm_rap_test_wk100 || p == &non_mvdm_rap_test_wk101 || p == &non_mvdm_rap_test_wk502);
    ++non_mvdm_rap_test_frees;
    return 0;
}

NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_use_get(LPCWSTR server, LPCWSTR name, DWORD level, LPBYTE *out)
{
    ++non_mvdm_rap_test_calls;
    NON_MVDM_RAP_TEST_CHECK(!server && level <= 1);
    if (!wcscmp(name, L"MISSING")) return NERR_UseNotFound;
    NON_MVDM_RAP_TEST_CHECK(!wcscmp(name, L"X:"));
    *out = level ? (LPBYTE)&non_mvdm_rap_test_use1 : (LPBYTE)&non_mvdm_rap_test_use0;
    return 0;
}

NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_use_del(LPCWSTR server, LPCWSTR name, DWORD force)
{
    ++non_mvdm_rap_test_calls;
    NON_MVDM_RAP_TEST_CHECK(!server);
    if (!wcscmp(name, L"X:")) {
        NON_MVDM_RAP_TEST_CHECK(force == USE_LOTS_OF_FORCE);
        return NERR_Success;
    }
    NON_MVDM_RAP_TEST_CHECK(force == USE_NOFORCE);
    if (!wcscmp(name, L"MISSING")) return NERR_UseNotFound;
    NON_MVDM_RAP_TEST_CHECK(!wcscmp(name, non_mvdm_rap_test_use1.ui1_remote));
    return NERR_Success;
}

static void non_mvdm_rap_test_use_release(void)
{
    XS_PARAMETER_HEADER h = {0};
    BYTE wire[64] = {0xa5};
    XS_NET_USE_GET_INFO query = {"MISSING", 0, wire, sizeof(wire), 0};
    XS_NET_USE_DEL remove = {query.UseName, USE_NOFORCE};
    non_mvdm_rap_test_calls = non_mvdm_rap_test_frees = 0;
    NON_MVDM_RAP_TEST_CHECK(!XsNetUseGetInfo(&h, &query, REM16_use_info_0, NULL));
    NON_MVDM_RAP_TEST_CHECK(h.Status == NERR_UseNotFound && !query.BufLen && wire[0] == 0xa5);
    h.Status = 0;
    NON_MVDM_RAP_TEST_CHECK(!XsNetUseDel(&h, &remove, NULL, NULL) && h.Status == NERR_UseNotFound);
    remove.UseName = "\\\\srv\\\x92\x86";
    NON_MVDM_RAP_TEST_CHECK(!XsNetUseDel(&h, &remove, NULL, NULL) && !h.Status);
    remove.UseName = "X:";
    remove.Force = USE_LOTS_OF_FORCE;
    NON_MVDM_RAP_TEST_CHECK(!XsNetUseDel(&h, &remove, NULL, NULL) && !h.Status);
    NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_calls == 4 && !non_mvdm_rap_test_frees);
}

NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_use_add(LPCWSTR server, DWORD level, LPBYTE data, LPDWORD error)
{
    USE_INFO_1 *p = (USE_INFO_1 *)data;
    ++non_mvdm_rap_test_calls;
    NON_MVDM_RAP_TEST_CHECK(!server && level == 1 && !error);
    if (non_mvdm_rap_test_fields == 4) {
        NON_MVDM_RAP_TEST_CHECK(!wcscmp(p->ui1_local, L"X:") && !wcscmp(p->ui1_remote, non_mvdm_rap_test_use1.ui1_remote));
        NON_MVDM_RAP_TEST_CHECK(!p->ui1_password && p->ui1_status == 2 && p->ui1_asg_type == MAXDWORD);
        NON_MVDM_RAP_TEST_CHECK(p->ui1_refcount == 3 && p->ui1_usecount == 7);
    } else {
        NON_MVDM_RAP_TEST_CHECK(p->ui1_local && !*p->ui1_local);
        NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_fields & 1 ? p->ui1_remote && !wcscmp(p->ui1_remote, L"A") : !p->ui1_remote);
        NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_fields & 2 ? p->ui1_password && !wcscmp(p->ui1_password, L"B") : !p->ui1_password);
    }
    return 0;
}

static void non_mvdm_rap_test_add(BYTE *wire, WORD capacity, WORD status)
{
    XS_PARAMETER_HEADER h = {0};
    XS_NET_USE_ADD p = {0};
    char descriptor[] = REM16_use_info_1;
    if (!non_mvdm_rap_test_offset(wire + 14)) descriptor[4] = REM_NULL_PTR;
    non_mvdm_rap_test_calls = 0;
    p.Level = 1;
    p.Buffer = wire;
    p.BufLen = capacity;
    NON_MVDM_RAP_TEST_CHECK(!XsNetUseAdd(&h, &p, descriptor, NULL));
    NON_MVDM_RAP_TEST_CHECK(h.Status == status && non_mvdm_rap_test_calls == (status == 0));
}

static void non_mvdm_rap_test_use_roundtrip(WORD level)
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
        non_mvdm_rap_test_calls = non_mvdm_rap_test_frees = 0;
        memset(storage, 0xa5, sizeof(storage));
        NON_MVDM_RAP_TEST_CHECK(!XsNetUseGetInfo(&h, &p, level ? REM16_use_info_1 : REM16_use_info_0, NULL));
        NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_calls == 1 && non_mvdm_rap_test_frees == 1 && h.Converter == gap);
        NON_MVDM_RAP_TEST_CHECK(storage[0] == 0xa5 && wire[capacity] == 0xa5);
        NON_MVDM_RAP_TEST_CHECK(p.TotalAvail == needed);
        if (capacity < fixed) {
            NON_MVDM_RAP_TEST_CHECK(h.Status == NERR_BufTooSmall && !p.BufLen && wire[0] == 0xa5);
            continue;
        }
        NON_MVDM_RAP_TEST_CHECK(h.Status == (capacity < needed ? ERROR_MORE_DATA : 0));
        NON_MVDM_RAP_TEST_CHECK(p.BufLen == capacity - gap);
        NON_MVDM_RAP_TEST_CHECK(!memcmp(wire, "X:", 3) && wire[8] == 0);
        if (level) {
            NON_MVDM_RAP_TEST_CHECK(!non_mvdm_rap_test_offset(wire + 14) && non_mvdm_rap_test_offset(wire + 18) == 0xffff0002);
            NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_offset(wire + 22) == 0x00070003);
        }
        if (capacity < needed) NON_MVDM_RAP_TEST_CHECK(!non_mvdm_rap_test_offset(wire + 10));
        else {
            DWORD start = capacity - sizeof(remote);
            NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_offset(wire + 10) == start && !memcmp(wire + start - gap, remote, sizeof(remote)));
        }
    }
    if (level) {
        non_mvdm_rap_test_fields = 4;
        non_mvdm_rap_test_add(wire, 25, NERR_BufTooSmall);
        non_mvdm_rap_test_add(wire, needed - 1, NERR_InternalError);
        non_mvdm_rap_test_add(wire, needed, 0);
    }
}

static void non_mvdm_rap_test_use_optional_fields(void)
{
    /* Packed offsets indicate presence. Absent fields consume no bytes. */
    for (non_mvdm_rap_test_fields = 0; non_mvdm_rap_test_fields < 4; ++non_mvdm_rap_test_fields) {
        BYTE wire[30] = {0};
        WORD size = 26;
        wire[10] = non_mvdm_rap_test_fields & 1;
        wire[14] = non_mvdm_rap_test_fields & 2;
        if (wire[10]) { memcpy(wire + size, "A", 2); size += 2; }
        if (wire[14]) { memcpy(wire + size, "B", 2); size += 2; }
        non_mvdm_rap_test_add(wire, size, 0);
    }
}

NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_service_control(LPCWSTR server, LPCWSTR name, DWORD op, DWORD arg, LPBYTE *out)
{
    ++non_mvdm_rap_test_calls;
    NON_MVDM_RAP_TEST_CHECK(!server && !wcscmp(name, L"ABC") && op == 1 && arg == 2);
    *out = (LPBYTE)&non_mvdm_rap_test_service;
    return 0;
}

static void non_mvdm_rap_test_service_control(void)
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
    non_mvdm_rap_test_calls = non_mvdm_rap_test_frees = 0;
    NON_MVDM_RAP_TEST_CHECK(!XsNetServiceControl(&h, &p, REM16_service_info_2, NULL));
    NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_calls == 1 && non_mvdm_rap_test_frees == 1 && !h.Status);
    NON_MVDM_RAP_TEST_CHECK(storage[0] == 0xa5 && wire[capacity] == 0xa5);
    NON_MVDM_RAP_TEST_CHECK(p.BufLen == 88 && wire[88] == 0xa5);
    NON_MVDM_RAP_TEST_CHECK(!memcmp(wire, "ABC", 4) && !memcmp(wire + 24, "text", 5));
    NON_MVDM_RAP_TEST_CHECK(wire[16] == 3 && non_mvdm_rap_test_offset(wire + 18) == non_mvdm_rap_test_service.svci2_code && wire[22] == 7);
}

NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_wksta_get(LPCWSTR server, DWORD level, LPBYTE *out)
{
    ++non_mvdm_rap_test_calls;
    NON_MVDM_RAP_TEST_CHECK(!server && (level == 100 || level == 101 || level == 502));
    *out = level == 100 ? (LPBYTE)&non_mvdm_rap_test_wk100 : level == 101 ? (LPBYTE)&non_mvdm_rap_test_wk101 : (LPBYTE)&non_mvdm_rap_test_wk502;
    return 0;
}

static void non_mvdm_rap_test_workstation(WORD level, WORD fixed, WORD last)
{
    BYTE storage[512], *wire = storage + 1;
    WORD needed = 0;
    non_mvdm_rap_test_wk502.wki502_collection_time=0x12345678;
    non_mvdm_rap_test_wk502.wki502_maximum_collection_count=70000;
    non_mvdm_rap_test_wk502.wki502_sess_timeout=11;
    for (int step = 0; step < 3; ++step) {
        XS_PARAMETER_HEADER h = {0};
        XS_NET_WKSTA_GET_INFO p = {0};
        WORD capacity = step == 0 ? fixed - 1 : step == 1 ? needed - 1 : needed;
        if (capacity > sizeof(storage) - 2) { NON_MVDM_RAP_TEST_CHECK(FALSE); return; }
        p.Level = level;
        p.Buffer = wire;
        p.BufLen = capacity;
        non_mvdm_rap_test_calls = non_mvdm_rap_test_frees = 0;
        memset(storage, 0xa5, sizeof(storage));
        NON_MVDM_RAP_TEST_CHECK(!XsNetWkstaGetInfo(&h, &p, level == 10 ? REMSmb_wksta_info_10 :
              level ? REMSmb_wksta_info_1 : REMSmb_wksta_info_0, NULL));
        NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_calls == (level == 10 ? 1u : 2u) && non_mvdm_rap_test_frees == non_mvdm_rap_test_calls);
        NON_MVDM_RAP_TEST_CHECK(storage[0] == 0xa5 && wire[capacity] == 0xa5);
        if (!step) {
            needed = p.TotalAvail;
            NON_MVDM_RAP_TEST_CHECK(h.Status == NERR_BufTooSmall && !p.BufLen && needed > fixed);
            continue;
        }
        NON_MVDM_RAP_TEST_CHECK(h.Status == (step == 1 ? ERROR_MORE_DATA : 0));
        NON_MVDM_RAP_TEST_CHECK(!h.Converter && p.BufLen == capacity && p.TotalAvail == needed);
        NON_MVDM_RAP_TEST_CHECK(!memcmp(wire + (level == 10 ? 12 : 22), "\6\1", 2));
        if (level != 10) {
            NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_offset(wire + 30) == 0x12345678);
            NON_MVDM_RAP_TEST_CHECK(!memcmp(wire + 34, "\xff\xff", 2));
            NON_MVDM_RAP_TEST_CHECK(!memcmp(wire + 56, "\x0b\0", 2));
            NON_MVDM_RAP_TEST_CHECK(!memcmp(wire + 80, "\1\0", 2));
            if (level == 1) NON_MVDM_RAP_TEST_CHECK(!memcmp(wire + 90, "\x0e\0", 2));
        }
        if (step == 2) {
            DWORD computer = non_mvdm_rap_test_offset(wire + (level == 10 ? 0 : 10));
            DWORD group = non_mvdm_rap_test_offset(wire + (level == 10 ? 8 : 18));
            DWORD tail = non_mvdm_rap_test_offset(wire + last);
            NON_MVDM_RAP_TEST_CHECK(computer >= fixed && computer <= (DWORD)needed - 5 && !memcmp(wire + computer, "HOST", 5));
            NON_MVDM_RAP_TEST_CHECK(group == computer + 5 && group <= (DWORD)needed - 6 && !memcmp(wire + group, "GROUP", 6));
            /* XP XsBoolToDigit emits '1' for the zeroed opportunistic-locking flag. */
            NON_MVDM_RAP_TEST_CHECK(tail >= fixed && tail < needed && (level == 0 ? wire[tail] == '1' : !wire[tail]));
            NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_offset(wire + (level == 0 ? 6 : level == 1 ? 82 : 0)) == fixed);
        }
    }
}

static unsigned non_mvdm_rap_test_messages;
NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_send(LPCWSTR server, LPCWSTR to, LPCWSTR from, LPBYTE data, DWORD size)
{
    const WCHAR expected[] = {0x4e2d, 0, L'A'};
    ++non_mvdm_rap_test_messages;
    NON_MVDM_RAP_TEST_CHECK(!server && !from && !wcscmp(to, L"HOST"));
    NON_MVDM_RAP_TEST_CHECK(size == sizeof(expected) && !memcmp(data, expected, sizeof(expected)));
    return ERROR_ACCESS_DENIED;
}

static void non_mvdm_rap_test_message_length(void)
{
    BYTE data[] = {0x92, 0x86, 0, 'A'};
    XS_PARAMETER_HEADER h = {0};
    XS_NET_MESSAGE_BUFFER_SEND p = {"HOST", data, sizeof(data)};
    NON_MVDM_RAP_TEST_CHECK(!XsNetMessageBufferSend(&h, &p, NULL, NULL));
    NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_messages == 1 && h.Status == ERROR_ACCESS_DENIED);
    p.BufLen = 0;
    NON_MVDM_RAP_TEST_CHECK(!XsNetMessageBufferSend(&h, &p, NULL, NULL));
    NON_MVDM_RAP_TEST_CHECK(non_mvdm_rap_test_messages == 1 && h.Status == NERR_NoRoom);
}

int main(void)
{
    non_mvdm_rap_test_message_length();
    non_mvdm_rap_test_use_roundtrip(0);
    non_mvdm_rap_test_use_roundtrip(1);
    non_mvdm_rap_test_use_optional_fields();
    non_mvdm_rap_test_use_release();
    non_mvdm_rap_test_service_control();
    non_mvdm_rap_test_workstation(0, 82, 76);
    non_mvdm_rap_test_workstation(1, 92, 86);
    non_mvdm_rap_test_workstation(10, 22, 18);
    printf("RAP product objects: %u checks, %u failures\n", non_mvdm_rap_test_checks, non_mvdm_rap_test_failures);
    return non_mvdm_rap_test_failures != 0;
}
