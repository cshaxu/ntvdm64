#pragma once
#include <windows.h>
/* Resolve the selected image for CreateProcessW. Capacity is in WCHARs. */
EXTERN_C DWORD common_native_application_path(PCWSTR image, PWSTR path, DWORD capacity);
