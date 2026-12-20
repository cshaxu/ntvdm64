#include "ntvdm-exe/command/include/command_launch.h"
#include "compat/include/mvdm_command_native_child.h"
#include "compat/include/command_services.h"
#include <winternl.h>

extern BOOL cmdXformEnvironment(char *, struct _STRING *);

BOOL ntvdm_command_initialize(void)
{
    static const compat_command_services services = {
        cmdXformEnvironment,
        mvdm_guest_location_acquire_vm, mvdm_guest_location_release
    };
    return compat_command_install(&services);
}
