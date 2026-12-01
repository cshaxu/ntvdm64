#include "precomp.h"

/* Use the production /Gz profile and reject calling-convention/type
 * mismatches. The original internal header relies on that build contract.
 * This is a declaration check, not a provider or runtime test. */
/* Apply strict type checks to these assertions after the product headers. */
#pragma warning(error: 4028 4047 4113 4133 4273)
LPVOID (WINAPI *wow_pointer_public_abi)(DWORD, DWORD, BOOL) = WOWGetVDMPointer;
LPVOID (APIENTRY *wow_resolve_public_abi)(VPVOID) = WOW32ResolveMemory;
C_ASSERT(sizeof(void *) == 4);
