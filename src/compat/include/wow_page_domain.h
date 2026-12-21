#pragma once
typedef struct mvdm_softpc_wow_window_words_view {
    unsigned long state,state2,exstyle,style,module;
    unsigned short module16,fnid;
} mvdm_softpc_wow_window_words_view;
typedef void (__cdecl *mvdm_softpc_wow_host_window_dispose)(void *);
int __cdecl mvdm_debug_task_register(unsigned long);
int __cdecl mvdm_debug_task_exchange(unsigned long,unsigned long);
void __cdecl mvdm_debug_task_retire(unsigned long,int);
int __cdecl mvdm_softpc_wow_page_domain_active(void);
int __cdecl mvdm_softpc_wow_page_domain_set_expected_windows_version(unsigned long);
int __cdecl mvdm_softpc_wow_page_domain_client_desktop_ready(void);
int __cdecl mvdm_softpc_wow_page_domain_refresh_window(unsigned long);
int __cdecl mvdm_softpc_wow_page_domain_publish_handle(unsigned long,const mvdm_softpc_wow_window_words_view *);
int __cdecl mvdm_softpc_wow_page_domain_cancel_native_adoption(unsigned long,unsigned long);
int __cdecl mvdm_softpc_wow_page_domain_retire_handle(unsigned short,unsigned long *);
unsigned long __cdecl mvdm_softpc_wow_page_domain_borrow_window(unsigned long);
unsigned long __cdecl mvdm_softpc_wow_page_domain_window_handle(unsigned short);
int __cdecl mvdm_softpc_wow_page_domain_release_window(unsigned long);
int __cdecl mvdm_softpc_wow_page_domain_release_retained_window(unsigned long);
int __cdecl mvdm_softpc_wow_page_domain_bind_window_host_storage(unsigned long,void *,mvdm_softpc_wow_host_window_dispose);
void *__cdecl mvdm_softpc_wow_page_domain_window_host_storage(unsigned long);
int __cdecl mvdm_softpc_wow_page_domain_retain_host_window(unsigned long,void *);
int __cdecl mvdm_softpc_wow_page_domain_read_window_identity(unsigned long,unsigned long *,unsigned long *);
int __cdecl mvdm_softpc_wow_page_domain_read_window_words_view(unsigned long,mvdm_softpc_wow_window_words_view *);
int __cdecl mvdm_softpc_wow_page_domain_exchange_client_context(unsigned long *,unsigned long,const unsigned long *);
int __cdecl mvdm_softpc_wow_page_domain_callback_window(unsigned long,unsigned long *);
int __cdecl mvdm_softpc_wow_page_domain_restore_callback(const unsigned long *);
int __cdecl mvdm_softpc_wow_page_domain_borrow_callback_window(unsigned long,unsigned long *);
