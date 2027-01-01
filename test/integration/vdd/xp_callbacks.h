#pragma once

/* The SDK defaults to the caller's compiler convention. A retail VDD
 * calls the public hooks and receives callbacks using stdcall. */
#define VDDInstallUserHook sdk_install_user_hook
#define VDDDeInstallUserHook sdk_deinstall_user_hook
#define VDDInstallIOHook sdk_install_io_hook
#define VDDDeInstallIOHook sdk_deinstall_io_hook
#include <nt_vdd.h>
#undef VDDInstallUserHook
#undef VDDDeInstallUserHook
#undef VDDInstallIOHook
#undef VDDDeInstallIOHook

BOOL WINAPI VDDInstallUserHook(HANDLE, void (WINAPI *)(USHORT), void (WINAPI *)(USHORT),
    void (WINAPI *)(void), void (WINAPI *)(void));
BOOL WINAPI VDDDeInstallUserHook(HANDLE);
#pragma comment(linker, "/alternatename:_VDDInstallUserHook@20=VDDInstallUserHook")
#pragma comment(linker, "/alternatename:_VDDDeInstallUserHook@4=VDDDeInstallUserHook")

typedef struct {
    void (WINAPI *inb)(WORD, BYTE *);
    FARPROC inw, insb, insw;
    void (WINAPI *outb)(WORD, BYTE);
    FARPROC outw, outsb, outsw;
} test_io_handlers;
C_ASSERT(sizeof(test_io_handlers) == sizeof(VDD_IO_HANDLERS));
BOOL WINAPI VDDInstallIOHook(HANDLE, WORD, PVDD_IO_PORTRANGE, test_io_handlers *);
VOID WINAPI VDDDeInstallIOHook(HANDLE, WORD, PVDD_IO_PORTRANGE);
#pragma comment(linker, "/alternatename:_VDDInstallIOHook@16=VDDInstallIOHook")
#pragma comment(linker, "/alternatename:_VDDDeInstallIOHook@12=VDDDeInstallIOHook")
