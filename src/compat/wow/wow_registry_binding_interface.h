#pragma once
#include "../include/wow_registry.h"
#undef RegCloseKey
#undef RegCreateKey
#undef RegDeleteKey
#undef RegEnumKey
#undef RegOpenKey
#undef RegOpenKeyEx
#undef RegQueryInfoKey
#undef RegQueryValue
#undef RegQueryValueEx
#undef RegSetValue
#undef RegSetValueEx
#define RegCloseKey wow_registry_close_key
#define RegCreateKey wow_registry_create_key
#define RegDeleteKey wow_registry_delete_key
#define RegEnumKey wow_registry_enum_key
#define RegOpenKey wow_registry_open_key
#define RegOpenKeyEx wow_registry_open_key_ex
#define RegQueryInfoKey wow_registry_query_info_key
#define RegQueryValue wow_registry_query_value
#define RegQueryValueEx wow_registry_query_value_ex
#define RegSetValue wow_registry_set_value
#define RegSetValueEx wow_registry_set_value_ex
LONG WINAPI RegCloseKey(HKEY);
LONG WINAPI RegCreateKey(HKEY,PCSTR,PHKEY);
LONG WINAPI RegDeleteKey(HKEY,PCSTR);
LONG WINAPI RegEnumKey(HKEY,DWORD,PSTR,DWORD);
LONG WINAPI RegOpenKey(HKEY,PCSTR,PHKEY);
LONG WINAPI RegOpenKeyEx(HKEY,PCSTR,DWORD,REGSAM,PHKEY);
LONG WINAPI RegQueryInfoKey(HKEY,PSTR,PDWORD,PDWORD,PDWORD,PDWORD,PDWORD,PDWORD,PDWORD,PDWORD,PDWORD,PFILETIME);
LONG WINAPI RegQueryValue(HKEY,PCSTR,PSTR,PLONG);
LONG WINAPI RegQueryValueEx(HKEY,PCSTR,PDWORD,PDWORD,PBYTE,PDWORD);
LONG WINAPI RegSetValue(HKEY,PCSTR,DWORD,PCSTR,DWORD);
LONG WINAPI RegSetValueEx(HKEY,PCSTR,DWORD,DWORD,const BYTE *,DWORD);
void WINAPI compat_wow_registry_binding_shutdown(void);
