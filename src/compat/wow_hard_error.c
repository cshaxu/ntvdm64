#include "include/wow_hard_error.h"
#include "immutable_binding.h"

static wow_hard_error_fn *present;

BOOL __cdecl wow_hard_error_bind(wow_hard_error_fn *provider)
{
    return compat_bind_once((PVOID volatile *)&present, (PVOID)provider);
}

LONG WINAPI wow_raise_hard_error(LONG status, ULONG count, ULONG mask,
    ULONG_PTR *parameters, ULONG options, ULONG *response)
{
    if (!present) return (LONG)0xC0000002L; /* STATUS_NOT_IMPLEMENTED */
    return present(status, count, mask, parameters, options, response);
}
