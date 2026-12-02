/* C-owned USER class assembly: reuse original layouts for the retained tables.
 * Consumed by classc.c only; not a B translation-unit interface. */
#include "compat/include/control-client/precomp.h"
#include "sxstypes.h"
UINT WINAPI wow_class_client_atom_name(ATOM, PUNICODE_STRING);
#define NtUserGetAtomName wow_class_client_atom_name
