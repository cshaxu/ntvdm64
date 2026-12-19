#include "xactsrvp.h"
NET_API_STATUS WINAPI fixture_server_enum(LPCWSTR,DWORD,LPBYTE *,DWORD,LPDWORD,LPDWORD,DWORD,LPCWSTR,LPDWORD);
NET_API_STATUS WINAPI fixture_net_free(LPVOID);
NET_API_STATUS WINAPI fixture_server_enum_ex(LPCWSTR,DWORD,LPBYTE *,DWORD,LPDWORD,LPDWORD,DWORD,LPCWSTR,LPCWSTR);
#define NetServerEnum fixture_server_enum
#define NetServerEnumEx fixture_server_enum_ex
#define NetApiBufferFree fixture_net_free
NET_API_STATUS WINAPI fixture_use_enum(LPCWSTR,DWORD,LPBYTE *,DWORD,LPDWORD,LPDWORD,LPDWORD);
#define NetUseEnum fixture_use_enum
