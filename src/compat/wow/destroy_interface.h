#pragma once
#include "wow_user_native_call_interface.h"
#include "native_return_interface.h"

/* USER can synchronously activate another WOW task during destruction. */
static BOOL WINAPI compat_wow_destroy_window(HWND window)
{COMPAT_WOW_NATIVE_RETURN(DestroyWindow(window),return FALSE,__FUNCTION__)}
#define DestroyWindow compat_wow_destroy_window
