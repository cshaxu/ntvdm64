/* Bind only the NetAPI boundary. The handlers and wire encoding are production code. */
#include "xactsrvp.h"
NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_use_get(LPCWSTR, LPCWSTR, DWORD, LPBYTE *);
NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_use_del(LPCWSTR, LPCWSTR, DWORD);
NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_use_add(LPCWSTR, DWORD, LPBYTE, LPDWORD);
NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_wksta_get(LPCWSTR, DWORD, LPBYTE *);
NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_service_control(LPCWSTR, LPCWSTR, DWORD, DWORD, LPBYTE *);
NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_net_free(LPVOID);
#define NetUseGetInfo non_mvdm_rap_test_fixture_use_get
#define NetUseDel non_mvdm_rap_test_fixture_use_del
#define NetUseAdd non_mvdm_rap_test_fixture_use_add
#define NetWkstaGetInfo non_mvdm_rap_test_fixture_wksta_get
#define NetServiceControl non_mvdm_rap_test_fixture_service_control
#define NetApiBufferFree non_mvdm_rap_test_fixture_net_free
#undef CP_OEMCP
#define CP_OEMCP 932
NET_API_STATUS WINAPI non_mvdm_rap_test_fixture_send(LPCWSTR, LPCWSTR, LPCWSTR, LPBYTE, DWORD);
#define NetMessageBufferSend non_mvdm_rap_test_fixture_send
