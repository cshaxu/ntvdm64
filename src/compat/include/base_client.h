#pragma once
typedef struct {HANDLE ConsoleHandle;} launcher_scope;
typedef struct {launcher_scope *ProcessParameters;} launcher_context;
launcher_context *launcher_current(void);
#undef NtCurrentPeb
#define NtCurrentPeb launcher_current
BOOL BaseCheckForVDM(HANDLE,DWORD *);
BOOL BaseCheckVDM(ULONG,PCWSTR,PCWSTR,PCWSTR,ANSI_STRING *,BASE_API_MSG *,ULONG *,DWORD,STARTUPINFOW *);
