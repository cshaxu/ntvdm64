#ifndef COMPAT_GUEST_NT_PATH_H
#define COMPAT_GUEST_NT_PATH_H
#include <windows.h>
struct _UNICODE_STRING;
struct _RTL_RELATIVE_NAME;
/* Same historical output ownership as RTL: caller releases the NT string with
 * RtlFreeUnicodeString or RtlFreeHeap. No borrowed host CWD handle is returned. */
BOOLEAN NTAPI compat_guest_dos_to_nt_path(PCWSTR,struct _UNICODE_STRING *,
    PWSTR *,struct _RTL_RELATIVE_NAME *);
#endif
