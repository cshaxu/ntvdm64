/* Exercise the product service handler and RAP packing without calling SCM. */
#include "xactsrvp.h"
#include <remdef.h>

static SERVICE_INFO_2 non_mvdm_netlib_test_reply;
static DWORD non_mvdm_netlib_test_service_status;
static unsigned non_mvdm_netlib_test_calls, non_mvdm_netlib_test_frees, non_mvdm_netlib_test_failures;
#define NON_MVDM_NETLIB_TEST_CHECK(x) do { if (!(x)) { printf("FAIL %d: %s\n", __LINE__, #x); ++non_mvdm_netlib_test_failures; } } while (0)

NET_API_STATUS NET_API_FUNCTION NetServiceControl(
    LPCWSTR server, LPCWSTR service, DWORD op, DWORD arg, LPBYTE *buffer)
{
    NON_MVDM_NETLIB_TEST_CHECK(!server && !wcscmp(service, SERVICE_SERVER) && op == 3 && arg == 2);
    ++non_mvdm_netlib_test_calls;
    *buffer = (LPBYTE)&non_mvdm_netlib_test_reply;
    return non_mvdm_netlib_test_service_status;
}

NET_API_STATUS NET_API_FUNCTION NetApiBufferFree(LPVOID buffer)
{
    NON_MVDM_NETLIB_TEST_CHECK(buffer == &non_mvdm_netlib_test_reply);
    ++non_mvdm_netlib_test_frees;
    return NO_ERROR;
}

static void non_mvdm_netlib_test_request(BYTE *wire, WORD capacity, WORD expected)
{
    XS_PARAMETER_HEADER header = {0};
    XS_NET_SERVICE_CONTROL params = {"server", 0x103, 0x102, wire, capacity};
    non_mvdm_netlib_test_calls = non_mvdm_netlib_test_frees = 0;
    NON_MVDM_NETLIB_TEST_CHECK(XsNetServiceControl(&header, &params, REM16_service_info_2, NULL) == STATUS_SUCCESS);
    NON_MVDM_NETLIB_TEST_CHECK(non_mvdm_netlib_test_calls == 1 && non_mvdm_netlib_test_frees == 1);
    NON_MVDM_NETLIB_TEST_CHECK(header.Status == expected && params.BufLen == (expected ? 0 : 88));
}

int main(void)
{
    BYTE storage[90], *wire = storage + 1;
    DWORD code;
    memset(storage, '!', sizeof(storage));
    non_mvdm_netlib_test_reply.svci2_name = L"LanmanServer";
    non_mvdm_netlib_test_reply.svci2_display_name = L"Server";
    non_mvdm_netlib_test_reply.svci2_text = L"Ready";
    non_mvdm_netlib_test_reply.svci2_status = SERVICE_INSTALLED;
    non_mvdm_netlib_test_reply.svci2_code = ERROR_SERVICE_SPECIFIC_ERROR;
    non_mvdm_netlib_test_reply.svci2_specific_error = 0x1234;
    non_mvdm_netlib_test_request(wire, 87, NERR_BufTooSmall);
    NON_MVDM_NETLIB_TEST_CHECK(wire[0] == '!' && wire[86] == '!');
    non_mvdm_netlib_test_request(wire, 88, NO_ERROR);
    memcpy(&code, wire + 18, sizeof(code));
    NON_MVDM_NETLIB_TEST_CHECK(!memcmp(wire, "SERVER", 7) && !memcmp(wire + 24, "Ready", 6));
    NON_MVDM_NETLIB_TEST_CHECK(code == 0x1234 && non_mvdm_netlib_test_reply.svci2_code == ERROR_SERVICE_SPECIFIC_ERROR);
    NON_MVDM_NETLIB_TEST_CHECK(!wcscmp(non_mvdm_netlib_test_reply.svci2_name, L"LanmanServer"));
    non_mvdm_netlib_test_reply.svci2_name = L"LanmanWorkstation";
    non_mvdm_netlib_test_reply.svci2_status = SERVICE_INSTALL_PENDING;
    non_mvdm_netlib_test_reply.svci2_code = SERVICE_NT_CCP_CODE(300, 1);
    non_mvdm_netlib_test_reply.svci2_text = NULL;
    non_mvdm_netlib_test_request(wire, 88, NO_ERROR);
    memcpy(&code, wire + 18, sizeof(code));
    NON_MVDM_NETLIB_TEST_CHECK(SERVICE_NT_WAIT_GET(code) == SERVICE_MAXTIME);
    NON_MVDM_NETLIB_TEST_CHECK(!memcmp(wire, "WORKSTATION", 12) && !wire[24]);
    non_mvdm_netlib_test_reply.svci2_name = L"123456789012345";
    non_mvdm_netlib_test_request(wire, 88, NO_ERROR);
    NON_MVDM_NETLIB_TEST_CHECK(!memcmp(wire, "123456789012345", 16));
    non_mvdm_netlib_test_reply.svci2_name = L"1234567890123456";
    non_mvdm_netlib_test_request(wire, 88, NERR_InternalError);
    NON_MVDM_NETLIB_TEST_CHECK(!memcmp(wire, "123456789012345", 16));
    non_mvdm_netlib_test_reply.svci2_name = NULL;
    non_mvdm_netlib_test_request(wire, 88, NERR_InternalError);
    non_mvdm_netlib_test_service_status = ERROR_ACCESS_DENIED;
    non_mvdm_netlib_test_request(wire, 88, ERROR_ACCESS_DENIED);
    NON_MVDM_NETLIB_TEST_CHECK(storage[0] == '!' && storage[89] == '!');
    if (non_mvdm_netlib_test_failures) return 1;
    puts("PASS service RAP: Unicode names, bounded fields, error mapping and release");
    return 0;
}
