#include "ntvdm-exe/command/include/command_launch.h"
#include "compat/command/command_services_interface.h"
extern BOOL cmdXformEnvironment(char *,struct _STRING *);

BOOL ntvdm_command_initialize(void)
{
    static const compat_command_services binding={
        .transform_environment=cmdXformEnvironment,
        .acquire_vm=mvdm_guest_location_acquire_vm,
        .release_location=mvdm_guest_location_release
    };
    return compat_command_install(&binding);
}
