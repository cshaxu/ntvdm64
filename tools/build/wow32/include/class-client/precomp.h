/* Private atom lookup for ClassNameToVersion. */
#include "control-client/precomp.h"
#include "sxstypes.h"
UINT WINAPI wow_class_client_atom_name(ATOM, PUNICODE_STRING);
#define NtUserGetAtomName wow_class_client_atom_name
