#ifndef COMPAT_COMMAND_SERVICES_H
#define COMPAT_COMMAND_SERVICES_H

#include <stdint.h>
#include <windows.h>
#include "guest_location.h"

enum {
    MVDM_COMMAND_SERVICE_NONE = 0,
    MVDM_COMMAND_SERVICE_INTERACTIVE = 1,
    MVDM_COMMAND_SERVICE_EXECUTE = 2
};

/* COMMAND supplies the original environment transform and CPU leases. */
struct _STRING;
typedef struct compat_command_services {
    /* Original COMMAND provider; synchronous, output released by RTL. */
    BOOL (*transform_environment)(char *, struct _STRING *);
    /* Capture borrows CCPU memory synchronously; no lease escapes the call. */
    int (*acquire_vm)(const mvdm_guest_location *, uint32_t, uint32_t, uint32_t,
        mvdm_guest_location_lease *);
    int (*release_location)(mvdm_guest_location_lease *, int);
} compat_command_services;

BOOL compat_command_install(const compat_command_services *services);
const compat_command_services *compat_command_current_services(void);

/* Borrowed per-thread stream snapshot for the original SetStdHandle sequence. */
BOOL __cdecl opennt_command_set_std_handle(DWORD standard_handle, HANDLE handle);
LPSTARTUPINFOA __cdecl opennt_command_child_startup(LPSTARTUPINFOA startup,
    LPSTARTUPINFOA child);

#endif
