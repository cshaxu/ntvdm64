#pragma once
#include <windows.h>
enum {
    COMMON_PROTOCOL_NATIVE_LAUNCH_NONE, COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,
    COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_GUI, COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_CUI,
    COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_GUI
};
static __inline BOOL common_protocol_native_launch_type_is_valid(DWORD n)
{
    return n && n <= COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_GUI;
}
static __inline BOOL common_protocol_native_launch_type_is_text(DWORD n)
{
    return n == COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI || n == COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_CUI;
}
static __inline DWORD common_protocol_native_launch_type_from_image(DWORD arch, DWORD kind)
{
    if (arch != IMAGE_FILE_MACHINE_I386 && arch != IMAGE_FILE_MACHINE_AMD64) return 0;
    if (kind != IMAGE_SUBSYSTEM_WINDOWS_GUI && kind != IMAGE_SUBSYSTEM_WINDOWS_CUI) return 0;
    return (arch == IMAGE_FILE_MACHINE_I386 ? COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI :
        COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_CUI) + (kind == IMAGE_SUBSYSTEM_WINDOWS_GUI);
}
