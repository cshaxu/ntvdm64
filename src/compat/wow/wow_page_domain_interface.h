#pragma once
int __cdecl mvdm_debug_task_register(unsigned long);
int __cdecl mvdm_debug_task_exchange(unsigned long,unsigned long);
void __cdecl mvdm_debug_task_retire(unsigned long,int);
int __cdecl compat_wow_softpc_wow_page_domain_active(void);
int __cdecl mvdm_softpc_wow_page_domain_set_expected_windows_version(unsigned long);
int __cdecl mvdm_softpc_wow_page_domain_client_desktop_ready(void);
int __cdecl mvdm_softpc_wow_page_domain_refresh_window(unsigned long);
unsigned long __cdecl mvdm_softpc_wow_page_domain_window_handle(unsigned short);
