#pragma once
#include <windows.h>
#include <stdint.h>
BOOL frontend_session_resource(const WCHAR *text,UINT_PTR *value);
BOOL frontend_session_window(const WCHAR *text,uint64_t *value);
