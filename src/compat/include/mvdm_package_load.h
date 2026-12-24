#pragma once
#include <windows.h>
HMODULE WINAPI mvdm_package_load(PCSTR image);
#undef LoadLibrary
#define LoadLibrary mvdm_package_load
