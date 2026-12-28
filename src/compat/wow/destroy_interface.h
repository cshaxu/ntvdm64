#pragma once
#include "native_return_interface.h"

/* USER can synchronously activate another WOW task on visibility, focus or destruction. */
static BOOL WINAPI compat_wow_destroy_window(HWND window)
{COMPAT_WOW_NATIVE_RETURN(DestroyWindow(window),return FALSE,__FUNCTION__)}
static BOOL WINAPI compat_wow_show_window(HWND window, int command)
{COMPAT_WOW_NATIVE_RETURN(ShowWindow(window,command),return FALSE,__FUNCTION__)}
static HWND WINAPI compat_wow_set_focus(HWND window)
{COMPAT_WOW_NATIVE_RETURN(SetFocus(window),return NULL,__FUNCTION__)}
#define SetFocus compat_wow_set_focus
#define ShowWindow compat_wow_show_window
#define DestroyWindow compat_wow_destroy_window
