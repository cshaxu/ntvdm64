#include "compat/include/dpmi_services.h"
#include "immutable_binding.h"

static const compat_dpmi_services *binding;

BOOL compat_dpmi_install(const compat_dpmi_services *services)
{
    return compat_bind_once((PVOID volatile *)&binding, services);
}

const compat_dpmi_services *compat_dpmi_current_services(void)
{
    if (!binding) RaiseFailFastException(NULL, NULL, 0);
    return binding;
}
