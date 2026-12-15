#include "include/mvdm_cpu_access.h"
#include "immutable_binding.h"

static const mvdm_cpu_access *binding;

BOOL mvdm_cpu_access_install(const mvdm_cpu_access *provider)
{
    return compat_bind_once((PVOID volatile *)&binding, provider);
}

const mvdm_cpu_access *mvdm_cpu_access_current(void)
{
    if (!binding) RaiseFailFastException(NULL, NULL, 0);
    return binding;
}
