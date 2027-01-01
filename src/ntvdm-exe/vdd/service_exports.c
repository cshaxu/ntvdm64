#include <windows.h>
#include <nt_vdd.h>

extern BYTE *ExpSim32GetVDMPointer(ULONG, ULONG, BYTE);

BYTE *WINAPI ntvdm_exe_vdd_map(ULONG address, ULONG size, BYTE protected_mode)
{
    return ExpSim32GetVDMPointer(address, size, protected_mode);
}

BOOL WINAPI ntvdm_exe_vdd_install_user_hook(HANDLE module,
    PFNVDD_UCREATE create, PFNVDD_UTERMINATE terminate,
    PFNVDD_UBLOCK block, PFNVDD_URESUME resume)
{
    return VDDInstallUserHook(module, create, terminate, block, resume);
}

BOOL WINAPI ntvdm_exe_vdd_deinstall_user_hook(HANDLE module)
{
    return VDDDeInstallUserHook(module);
}
