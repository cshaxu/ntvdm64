#pragma once
#include "wow_user_native_call.h"
#include "native_return.h"

/* USER can synchronously activate another WOW task during destruction. */
static BOOL WINAPI destroy_window(HWND window)
{WOW_NATIVE_RETURN(DestroyWindow(window),return FALSE,__FUNCTION__)}
#define DestroyWindow destroy_window
