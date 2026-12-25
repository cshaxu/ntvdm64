#pragma once
#include <windows.h>
/* XP ANSI read surface. Never pass a projected HKEY to ADVAPI32. */
LSTATUS WINAPI ntvdm_shadow_reg_close_key(HKEY key);
LSTATUS WINAPI ntvdm_shadow_reg_open_key_ex(HKEY parent,PCSTR path,DWORD options,REGSAM access,HKEY *key);
LSTATUS WINAPI ntvdm_shadow_reg_query_value_ex(HKEY key,PCSTR name,DWORD *reserved,DWORD *kind,BYTE *data,DWORD *size);
LSTATUS WINAPI ntvdm_shadow_reg_enum_value(HKEY key,DWORD index,PSTR name,DWORD *length,DWORD *reserved,DWORD *kind,BYTE *data,DWORD *size);
LSTATUS WINAPI ntvdm_shadow_reg_query_info_key(HKEY key,PSTR className,DWORD *length,DWORD *reserved,DWORD *children,
    DWORD *maxChild,DWORD *maxClass,DWORD *values,DWORD *maxName,DWORD *maxData,DWORD *descriptor,FILETIME *written);
#undef RegQueryInfoKey
#undef RegOpenKeyEx
#undef RegEnumValue
#undef RegQueryValueEx
#define RegCloseKey ntvdm_shadow_reg_close_key
#define RegEnumValue ntvdm_shadow_reg_enum_value
#define RegOpenKeyEx ntvdm_shadow_reg_open_key_ex
#define RegQueryInfoKey ntvdm_shadow_reg_query_info_key
#define RegQueryValueEx ntvdm_shadow_reg_query_value_ex
BOOL compat_wow_shadow_registry_initialize(void);
void compat_wow_shadow_registry_shutdown(void);
LONG WINAPI ntvdm_shadow_reg_open_key(HKEY,LPCSTR,HKEY *);
LONG WINAPI ntvdm_shadow_reg_create_key(HKEY,LPCSTR,HKEY *);
LONG WINAPI ntvdm_shadow_reg_delete_key(HKEY,LPCSTR);
LONG WINAPI ntvdm_shadow_reg_query_value(HKEY,LPCSTR,LPSTR,LONG *);
LONG WINAPI ntvdm_shadow_reg_set_value(HKEY,LPCSTR,DWORD,LPCSTR,DWORD);
LONG WINAPI ntvdm_shadow_reg_set_value_ex(HKEY,LPCSTR,DWORD,DWORD,const BYTE *,DWORD);
LONG WINAPI ntvdm_shadow_reg_enum_key(HKEY,DWORD,LPSTR,DWORD);
