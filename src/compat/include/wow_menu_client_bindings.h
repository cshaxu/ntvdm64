#ifndef WOW_MENU_CLIENT_BINDINGS_H
#define WOW_MENU_CLIENT_BINDINGS_H
#include "wow_user_object_bindings.h"
#include "wow_task_order_bindings.h"

/* Caller holds the USER owner lock. Borrowed menus stay with USER32. */
BOOL WINAPI wow_menu_client_register_created(wow_task_order_process *, DWORD, HMENU);
BOOL WINAPI wow_menu_client_retire_destroyed(wow_task_order_process *);
BOOL WINAPI wow_menu_client_destroy_object(wow_task_order_process *,
    wow_cleanup_handle *);
HMENU WINAPI wow_menu_client_full_handle(wow_user_object_table *, HMENU);
struct wow_cleanup_context;
void WINAPI wow_menu_client_cleanup(struct wow_cleanup_context *, wow_cleanup_handle *);
#endif
