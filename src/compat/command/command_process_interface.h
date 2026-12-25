#pragma once
#include <windows.h>
typedef struct compat_command_child_request compat_command_child_request;
typedef void (*compat_command_start_fn)(void *,compat_command_child_request *);
void compat_command_bind_start(compat_command_start_fn,void *);
struct compat_command_child_request {
    const struct compat_host_context *host;
    LPCSTR application;
    LPSTR command;
    LPSECURITY_ATTRIBUTES process_attributes,thread_attributes;
    BOOL inherit;
    DWORD flags;
    LPVOID environment;
    LPCSTR directory,guest_directory;
    LPSTARTUPINFOA startup;
    LPPROCESS_INFORMATION process;
    unsigned service;
    const char *service_tail;
    HANDLE streams[3];
    DWORD stream_kinds[3];
    BOOL created;
    DWORD error;
};
DWORD compat_command_start_child(compat_command_child_request *);
