#define WOW_ORIGINAL_MENU_CLIENT
#include "wow_menu_resource_bindings.h"

/* XP clmenu SetMenu always requests redraw (TRUE). Keep the original wrapper
 * distinct from the bound native provider; both use its existing callout path. */
#undef SetMenu
#define SetMenu wow_user_set_menu
#define NtUserSetMenu(window, menu, redraw) wow_menu_native_SetMenu(window, menu)
