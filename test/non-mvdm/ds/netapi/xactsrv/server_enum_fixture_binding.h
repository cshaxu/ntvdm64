#include "xactsrvp.h"
NET_API_STATUS WINAPI fixture_server_enum(LPCWSTR,DWORD,LPBYTE *,DWORD,LPDWORD,LPDWORD,DWORD,LPCWSTR,LPDWORD);
NET_API_STATUS WINAPI non_mvdm_xactsrv_test_fixture_net_free(LPVOID);
#define NetServerEnum fixture_server_enum
#define NetApiBufferFree non_mvdm_xactsrv_test_fixture_net_free
NET_API_STATUS WINAPI fixture_use_enum(LPCWSTR,DWORD,LPBYTE *,DWORD,LPDWORD,LPDWORD,LPDWORD);
#define NetUseEnum fixture_use_enum
