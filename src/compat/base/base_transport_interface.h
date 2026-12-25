#pragma once
typedef struct {
 LONG (*status)(DWORD);
 LONG (*check)(BASE_CHECKVDM_MSG *);
 LONG (*get)(BASE_GET_NEXT_VDM_COMMAND_MSG *,ULONGLONG *);
 LONG (*exit_vdm)(BOOL,BOOL,ULONG,ULONG *);
 LONG (*exit_code)(HANDLE,ULONG *);
 LONG (*reenter)(ULONG);
 LONG (*register_wow)(ULONG);
 LONG (*first)(ULONG *);
} compat_base_transport;
void compat_base_bind_transport(const compat_base_transport *);
#include "../worker/mvdm_softpc_observation_interface.h"
struct compat_console_activation;
void compat_base_set_activation(DWORD (*)(struct compat_console_activation *,BOOL),struct compat_console_activation *);
BOOL compat_base_is_console_handle(HANDLE);
DWORD compat_base_adopt_standard_handles(HANDLE *,HANDLE *,HANDLE *);
LONG compat_base_client(const compat_base_transport **);
LONG compat_base_next(BASE_GET_NEXT_VDM_COMMAND_MSG *);
LONG compat_base_exit(BASE_EXIT_VDM_MSG *);
