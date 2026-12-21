#pragma once
typedef struct {
 LONG (*status)(DWORD);
 LONG (*check)(BASE_CHECKVDM_MSG *);
 LONG (*get)(BASE_GET_NEXT_VDM_COMMAND_MSG *,HANDLE *,ULONGLONG *);
 LONG (*update)(BASE_UPDATE_VDM_ENTRY_MSG *);
 LONG (*exit_vdm)(BOOL,BOOL,ULONG,ULONG *);
 LONG (*exit_code)(HANDLE,ULONG *);
 LONG (*reenter)(ULONG);
 LONG (*register_wow)(ULONG);
 LONG (*first)(ULONG *);
} ntvdm_base_transport;
void ntvdm_base_bind_transport(const ntvdm_base_transport *);
ULONGLONG ntvdm_base_observation_direct(void);
struct compat_console_activation;
void ntvdm_base_set_activation(DWORD (*)(struct compat_console_activation *,BOOL),struct compat_console_activation *);
BOOL OpenNtBaseIsConsoleHandle(HANDLE);
DWORD OpenNtBaseAdoptStandardHandles(HANDLE *,ULONG,ULONG,HANDLE *,ULONG,ULONG,HANDLE *);
LONG NTAPI NtvdmBaseClientCallServer(PCSR_API_MSG,void *,ULONG,ULONG);
