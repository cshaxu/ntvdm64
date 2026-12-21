#pragma once
#include <windows.h>
#include "guest_location.h"
enum { MVDM_COMMAND_SERVICE_NONE, MVDM_COMMAND_SERVICE_INTERACTIVE, MVDM_COMMAND_SERVICE_EXECUTE };
struct _STRING;
typedef struct {
    BOOL (*transform_environment)(char *,struct _STRING *);
    int (*acquire_vm)(const mvdm_guest_location *,uint32_t,uint32_t,uint32_t,mvdm_guest_location_lease *);
    int (*release_location)(mvdm_guest_location_lease *,int);
} compat_command_services;
BOOL compat_command_install(const compat_command_services *);
const compat_command_services *compat_command_current_services(void);
BOOL __cdecl opennt_command_set_std_handle(DWORD,HANDLE);
LPSTARTUPINFOA __cdecl opennt_command_child_startup(LPSTARTUPINFOA,LPSTARTUPINFOA);
