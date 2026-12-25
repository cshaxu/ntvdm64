#pragma once
#include <windows.h>
/* Resolve the selected image for CreateProcessW. Capacity is in WCHARs. */
EXTERN_C DWORD lib_win32_file_native_application_path(PCWSTR image, PWSTR out_path, DWORD capacity);
