/* Bind only the NetAPI boundary. The handlers and wire encoding are production code. */
#include "xactsrvp.h"
NET_API_STATUS WINAPI fixture_use_get(LPCWSTR, LPCWSTR, DWORD, LPBYTE *);
NET_API_STATUS WINAPI fixture_use_add(LPCWSTR, DWORD, LPBYTE, LPDWORD);
NET_API_STATUS WINAPI fixture_wksta_get(LPCWSTR, DWORD, LPBYTE *);
NET_API_STATUS WINAPI fixture_service_control(LPCWSTR, LPCWSTR, DWORD, DWORD, LPBYTE *);
NET_API_STATUS WINAPI fixture_net_free(LPVOID);
#define NetUseGetInfo fixture_use_get
#define NetUseAdd fixture_use_add
#define NetWkstaGetInfo fixture_wksta_get
#define NetServiceControl fixture_service_control
#define NetApiBufferFree fixture_net_free
#undef CP_OEMCP
#define CP_OEMCP 932
NET_API_STATUS WINAPI fixture_send(LPCWSTR, LPCWSTR, LPCWSTR, LPBYTE, DWORD);
#define NetMessageBufferSend fixture_send
