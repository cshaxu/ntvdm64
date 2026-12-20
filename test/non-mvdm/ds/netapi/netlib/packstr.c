/* Exercise the product service handler and RAP packing without calling SCM. */
#include "xactsrvp.h"
#include <remdef.h>

static SERVICE_INFO_2 reply;
static DWORD service_status;
static unsigned calls, frees, failures;
#define CHECK(x) do { if (!(x)) { printf("FAIL %d: %s\n", __LINE__, #x); ++failures; } } while (0)

NET_API_STATUS NET_API_FUNCTION NetServiceControl(
    LPCWSTR server, LPCWSTR service, DWORD op, DWORD arg, LPBYTE *buffer)
{
    CHECK(!server && !wcscmp(service, SERVICE_SERVER) && op == 3 && arg == 2);
    ++calls;
    *buffer = (LPBYTE)&reply;
    return service_status;
}

NET_API_STATUS NET_API_FUNCTION NetApiBufferFree(LPVOID buffer)
{
    CHECK(buffer == &reply);
    ++frees;
    return NO_ERROR;
}

static void request(BYTE *wire, WORD capacity, WORD expected)
{
    XS_PARAMETER_HEADER header = {0};
    XS_NET_SERVICE_CONTROL params = {"server", 0x103, 0x102, wire, capacity};
    calls = frees = 0;
    CHECK(XsNetServiceControl(&header, &params, REM16_service_info_2, NULL) == STATUS_SUCCESS);
    CHECK(calls == 1 && frees == 1);
    CHECK(header.Status == expected && params.BufLen == (expected ? 0 : 88));
}

int main(void)
{
    BYTE storage[90], *wire = storage + 1;
    DWORD code;
    memset(storage, '!', sizeof(storage));
    reply.svci2_name = L"LanmanServer";
    reply.svci2_display_name = L"Server";
    reply.svci2_text = L"Ready";
    reply.svci2_status = SERVICE_INSTALLED;
    reply.svci2_code = ERROR_SERVICE_SPECIFIC_ERROR;
    reply.svci2_specific_error = 0x1234;
    request(wire, 87, NERR_BufTooSmall);
    CHECK(wire[0] == '!' && wire[86] == '!');
    request(wire, 88, NO_ERROR);
    memcpy(&code, wire + 18, sizeof(code));
    CHECK(!memcmp(wire, "SERVER", 7) && !memcmp(wire + 24, "Ready", 6));
    CHECK(code == 0x1234 && reply.svci2_code == ERROR_SERVICE_SPECIFIC_ERROR);
    CHECK(!wcscmp(reply.svci2_name, L"LanmanServer"));
    reply.svci2_name = L"LanmanWorkstation";
    reply.svci2_status = SERVICE_INSTALL_PENDING;
    reply.svci2_code = SERVICE_NT_CCP_CODE(300, 1);
    reply.svci2_text = NULL;
    request(wire, 88, NO_ERROR);
    memcpy(&code, wire + 18, sizeof(code));
    CHECK(SERVICE_NT_WAIT_GET(code) == SERVICE_MAXTIME);
    CHECK(!memcmp(wire, "WORKSTATION", 12) && !wire[24]);
    reply.svci2_name = L"123456789012345";
    request(wire, 88, NO_ERROR);
    CHECK(!memcmp(wire, "123456789012345", 16));
    reply.svci2_name = L"1234567890123456";
    request(wire, 88, NERR_InternalError);
    CHECK(!memcmp(wire, "123456789012345", 16));
    reply.svci2_name = NULL;
    request(wire, 88, NERR_InternalError);
    service_status = ERROR_ACCESS_DENIED;
    request(wire, 88, ERROR_ACCESS_DENIED);
    CHECK(storage[0] == '!' && storage[89] == '!');
    if (failures) return 1;
    puts("PASS service RAP: Unicode names, bounded fields, error mapping and release");
    return 0;
}
