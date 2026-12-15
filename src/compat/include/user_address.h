#pragma once
#include <windows.h>
static __inline ULONG_PTR host_maximum_user_address(void)
{
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return (ULONG_PTR)info.lpMaximumApplicationAddress;
}
