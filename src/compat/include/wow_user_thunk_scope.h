#ifndef WOW_USER_THUNK_SCOPE_H
#define WOW_USER_THUNK_SCOPE_H
#include "wow_thunk_provider.h"
/* Opaque pointers preserve selected original x86 /Gz ABI without layouts. */
ULONG WINAPI wow_user_invoke_thunk(wow_thunk_procedure, struct _VDMFRAME *);
/* Original service contract; the worker remains presentation owner. */
ULONG __cdecl wow_user_sys_error_box(LPSTR, LPSTR, USHORT, USHORT, USHORT);
#endif
