#pragma once
#include <wowuserp.h>
#undef CURRENTPTD
#define CURRENTPTD() (*(PTD *)&opennt_support_current_teb()->WOW32Reserved)
#undef GetWindowLong
#undef GetClassLong
#undef SetClassLong
#define GetWindowLong wow_user_get_window_longA
#define GetClassLong wow_user_get_class_longA
#define SetClassLong wow_user_set_class_longA
