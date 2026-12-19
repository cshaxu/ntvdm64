#include "wow_task_profile_bindings.h"
#include "immutable_binding.h"

static wow_profile_int_provider profile_int;

BOOL WINAPI wow_profile_bind(wow_profile_int_provider provider)
{
    return compat_bind_once_with_conflict((PVOID volatile *)&profile_int,
        (PVOID)provider, ERROR_INVALID_PARAMETER);
}

UINT WINAPI wow_profile_int(UINT section, LPCWSTR key, UINT fallback)
{
    UINT value;
    if (!profile_int) RaiseFailFastException(NULL, NULL, 0);
    profile_int(NULL, section, key, fallback, &value, 0);
    return value;
}
