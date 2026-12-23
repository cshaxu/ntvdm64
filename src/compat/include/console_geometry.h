#pragma once
#include <windows.h>
static inline SHORT ntvdm_console_return_height(SHORT lines)
{ return lines>=47?50:lines>=36?43:lines>=27?28:lines>=24?25:22; }
