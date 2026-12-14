#include "wow_task_profile_bindings.h"

static wow_profile_int_provider profile_int;

BOOL WINAPI wow_profile_bind(wow_profile_int_provider provider)
{
    if (!provider || (profile_int && profile_int != provider)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    profile_int = provider;
    return TRUE;
}

UINT WINAPI wow_profile_int(UINT section, LPCWSTR key, UINT fallback)
{
    UINT value;
    if (!profile_int) RaiseFailFastException(NULL, NULL, 0);
    profile_int(NULL, section, key, fallback, &value, 0);
    return value;
}
