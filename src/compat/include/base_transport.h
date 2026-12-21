#pragma once
typedef struct ntvdm_base_request { BASE_API_MSG *msg; ULONG op; USHORT flags; } ntvdm_base_request;
typedef struct ntvdm_base_command_state { BOOL activate,observe; } ntvdm_base_command_state;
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
 void (*decode)(void *,ULONG,ULONG,ntvdm_base_request *);
 void (*command_state)(const ntvdm_base_request *,LONG,ntvdm_base_command_state *);
} ntvdm_base_transport;
void BaseDecodeVdmRequest(void *,ULONG,ULONG,ntvdm_base_request *);
void BaseReadVdmCommandState(const ntvdm_base_request *,LONG,ntvdm_base_command_state *);
void ntvdm_base_bind_transport(const ntvdm_base_transport *);
ULONGLONG ntvdm_base_observation_direct(void);
struct compat_console_activation;
void ntvdm_base_set_activation(DWORD (*)(struct compat_console_activation *,BOOL),struct compat_console_activation *);
BOOL OpenNtBaseIsConsoleHandle(HANDLE);
DWORD OpenNtBaseAdoptStandardHandles(HANDLE *,ULONG,ULONG,HANDLE *,ULONG,ULONG,HANDLE *);
LONG NTAPI NtvdmBaseClientCallServer(PCSR_API_MSG,void *,ULONG,ULONG);
