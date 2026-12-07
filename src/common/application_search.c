#include "application_search.h"
#include "lib-win32/process-image/application_search.h"

DWORD common_resolve_application(PCWSTR image,PWSTR output,DWORD capacity)
{
    return win32_resolve_application(image,output,capacity);
}
