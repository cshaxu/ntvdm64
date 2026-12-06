#ifndef COMPAT_GUEST_DRIVES_H
#define COMPAT_GUEST_DRIVES_H
#include <windows.h>

typedef struct compat_guest_drives compat_guest_drives;

/* Explicit instance; never changes the host process map or current directory.
 * Caller supplies the INI path obtained from the product system root.
 * Filesystem names only: DOS device dispatch belongs to the calling adapter.
 * Close requires all users to have retired. Outputs use the process heap. */
/* Success with *output == NULL means no configured mapping. */
DWORD compat_guest_drives_open(PCWSTR ini, compat_guest_drives **output);
/* Share the immutable map and snapshot independent per-drive CWDs and private SUBST definitions.
 * Closing either context does not invalidate the other's mapping. */
DWORD compat_guest_drives_clone_context(compat_guest_drives *source,
    compat_guest_drives **output);
void compat_guest_drives_close(compat_guest_drives *drives);
/* Guest input resolves once to guest absolute and ordinary host DOS/UNC paths.
 * Native device names belong only to query_device, not host path consumers. */
DWORD compat_guest_drives_resolve(compat_guest_drives *drives, PCWSTR input,
    PWSTR *guest_absolute, PWSTR *host_absolute);
/* Resolve a two-name operation under one current-directory snapshot. */
DWORD compat_guest_drives_resolve_pair(compat_guest_drives *drives,
    PCWSTR first,PCWSTR second,PWSTR *host_first,PWSTR *host_second);
DWORD compat_guest_drives_set_directory(compat_guest_drives *drives, PCWSTR input);
/* DOS per-drive directory updates do not implicitly change the default drive.
 * Indices are zero-based. Selecting a drive preserves its remembered CWD. */
DWORD compat_guest_drives_set_drive_directory(compat_guest_drives *,PCWSTR);
DWORD compat_guest_drives_select_drive(compat_guest_drives *,unsigned);
DWORD compat_guest_drives_get_drive_directory(compat_guest_drives *,unsigned,PWSTR *);
DWORD compat_guest_drives_get_directory(compat_guest_drives *drives, PWSTR *output);
DWORD compat_guest_drives_short_path(compat_guest_drives *drives, PCWSTR input,
    PWSTR *guest_short);
DWORD compat_guest_drives_mask(compat_guest_drives *drives);
DWORD compat_guest_drives_logical_mask(compat_guest_drives *drives);
/* Configured NT target or private SUBST target, QueryDosDevice multi-string ABI. */
DWORD compat_guest_drives_query_device(compat_guest_drives *,unsigned,PWSTR,DWORD);
/* Private DOS SUBST; never creates/removes a host device definition. */
DWORD compat_guest_drives_subst(compat_guest_drives *,unsigned,PCWSTR,DWORD);
void compat_guest_drives_free(PWSTR text);
#endif
