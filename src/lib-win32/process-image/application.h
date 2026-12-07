#ifndef WIN32_PROCESS_IMAGE_APPLICATION_H
#define WIN32_PROCESS_IMAGE_APPLICATION_H

#include <windows.h>

/* A resolver sees the launcher's explicit namespace for this call. */
typedef DWORD (*win32_application_resolver)(void *, PCWSTR, PWSTR, DWORD);

typedef struct win32_application {
    PWSTR *arguments;
    PCWSTR image;
    PCWSTR command;
    BOOL classified;
    DWORD type;
    DWORD native_error;
    DWORD machine;
    DWORD subsystem;
} win32_application;

/* Paths and rewritten commands, if used, borrow the caller's buffers. */
DWORD win32_application_identify(PCWSTR command, win32_application_resolver resolve,
    void *context, PWSTR path, DWORD path_capacity, PWSTR normalized,
    DWORD normalized_capacity, win32_application *application);
void win32_application_release(win32_application *application);

#endif
