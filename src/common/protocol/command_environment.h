#pragma once
#include <wchar.h>
#define COMMAND_FRONTEND "NTVDM_FRONTEND_CAPABILITY"
#define COMMAND_EXECUTION "NTVDM_EXECUTION_CONSOLE"
#define CONSOLE_COMMAND_CWD "NTVDM_COMMAND_CWD_V1"
#define CONSOLE_COMMAND_CWD_W L"" CONSOLE_COMMAND_CWD
#define CONSOLE_COMMAND_STREAMS_ENV "NTVDM_COMMAND_STREAMS_V1"
#define CONSOLE_COMMAND_STREAMS_ENTRY CONSOLE_COMMAND_STREAMS_ENV "="
#define CONSOLE_COMMAND_STREAMS_WENTRY L"" CONSOLE_COMMAND_STREAMS_ENTRY

/* Launcher bindings never survive a change of command owner. */
static __inline int command_binding_entry(const wchar_t *p)
{
    return !_wcsnicmp(p,L"" COMMAND_FRONTEND L"=",sizeof(COMMAND_FRONTEND)) ||
           !_wcsnicmp(p,L"" COMMAND_EXECUTION L"=",sizeof(COMMAND_EXECUTION)) ||
           !_wcsnicmp(p,CONSOLE_COMMAND_STREAMS_WENTRY,sizeof(CONSOLE_COMMAND_STREAMS_ENV));
}
