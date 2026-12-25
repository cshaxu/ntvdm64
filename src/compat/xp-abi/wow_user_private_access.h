#pragma once
#include "wowuserp.h"
#undef CURRENTPTD
#define CURRENTPTD() (*(PTD *)&opennt_support_current_teb()->WOW32Reserved)
#undef GetWindowLong
#undef GetClassLong
#undef SetClassLong
#define GetWindowLong compat_wow_user_get_window_long_a
#define GetClassLong compat_wow_user_get_class_long_a
#define SetClassLong compat_wow_user_set_class_long_a
