#ifndef WIN32_APPLICATION_SEARCH_H
#define WIN32_APPLICATION_SEARCH_H
#include <windows.h>
#include <wchar.h>
static __inline BOOL win32_image_has_extension(PCWSTR image)
{
    PCWSTR dot=wcsrchr(image,L'.'),slash=wcsrchr(image,L'\\');
    PCWSTR forward=wcsrchr(image,L'/');
    if(forward && (!slash || forward>slash))slash=forward;
    return dot && (!slash || dot>slash);
}

#ifdef __cplusplus
extern "C" {
#endif
/* Explicit namespace, borrowed for this synchronous call only. probe resolves
 * one candidate and verifies a non-directory file; it must not search or fall
 * back to a different namespace. path has GetEnvironmentVariableW size semantics.
 * The shared algorithm owns search ordering and extension completion. */
typedef DWORD (*win32_application_probe)(void *,PCWSTR,PWSTR,DWORD);
typedef DWORD (*win32_application_path)(void *,PWSTR,DWORD);
DWORD win32_resolve_application_in(PCWSTR image,PWSTR output,DWORD capacity,
    win32_application_probe probe,win32_application_path path,void *context);
/* Borrow an immutable PATH for this call only, separate from output.
 * NULL or empty selects no directories, never the process environment. */
DWORD win32_resolve_application_on_path(PCWSTR image,PCWSTR paths,PWSTR output,DWORD capacity,
    win32_application_probe probe,void *context);
DWORD win32_resolve_application(PCWSTR image,PWSTR output,DWORD capacity);
DWORD win32_resolve_application_with_path(PCWSTR image,PCWSTR paths,PWSTR output,DWORD capacity);
#ifdef __cplusplus
}
#endif
#endif
