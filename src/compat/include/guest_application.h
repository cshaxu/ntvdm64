#ifndef COMPAT_GUEST_APPLICATION_H
#define COMPAT_GUEST_APPLICATION_H
#include "guest_drives.h"
/* Synchronous CPU admission. paths is the captured guest PATH (NULL = empty).
 * Result is an owned-by-caller native image path. No environment or VM lookup
 * occurs here; context must remain alive for the call. No host-name fallback. */
DWORD compat_guest_application_resolve(compat_guest_drives *,PCWSTR image,
    PCWSTR paths,PWSTR output,DWORD capacity);
/* Direct-image command only (not a shell expression). Resolve argv[0] and
 * preserve the argument tail verbatim. Caller frees result with
 * compat_guest_drives_free. No result survives failure. */
DWORD compat_guest_application_command(compat_guest_drives *,PCWSTR command,
    PCWSTR paths,PWSTR *result);
#endif
