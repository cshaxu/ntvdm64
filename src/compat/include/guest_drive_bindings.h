#ifndef COMPAT_GUEST_DRIVE_BINDINGS_H
#define COMPAT_GUEST_DRIVE_BINDINGS_H
/* Only COMMAND and the OEM environment thunk, after SDK declarations.
 * The generic ANSI macros in COMMAND expand to these same two functions. */
#include "guest_fs.h"
#define GetEnvironmentVariableA compat_fs_GetEnvironmentVariableA
#define SetEnvironmentVariableA compat_fs_SetEnvironmentVariableA
#endif
