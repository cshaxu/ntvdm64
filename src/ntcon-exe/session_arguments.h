#pragma once
#include <windows.h>
#include <stdint.h>
BOOL frontend_session_hex(PCWSTR,uint64_t *);
BOOL frontend_session_resource(PCWSTR,UINT_PTR *);
