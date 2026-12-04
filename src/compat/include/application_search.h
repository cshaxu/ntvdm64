#ifndef COMPAT_APPLICATION_SEARCH_H
#define COMPAT_APPLICATION_SEARCH_H
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Explicit namespace, borrowed for this synchronous call only. probe resolves
 * one candidate and verifies a non-directory file; it must not search or fall
 * back to a different namespace. path has GetEnvironmentVariableW size semantics.
 * The shared algorithm owns search ordering and extension completion. */
typedef DWORD (*compat_application_probe)(void *,PCWSTR,PWSTR,DWORD);
typedef DWORD (*compat_application_path)(void *,PWSTR,DWORD);
DWORD compat_resolve_application_in(PCWSTR image,PWSTR output,DWORD capacity,
    compat_application_probe probe,compat_application_path path,void *context);
#ifdef __cplusplus
}
#endif
#endif
