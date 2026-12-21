#ifndef OPENNT_BASE_COMMAND_H
#define OPENNT_BASE_COMMAND_H
#include "common/protocol/vdm_protocol.h"
#include "common/protocol/dos_observation.h"
/* Decoded CheckVDM ConsoleHandle carries only one of these service-local
 * semantic sentinels.  A native Console handle is never serialized. */
#define OPENNT_BASE_CONSOLE_NEW ((HANDLE)0)
#define OPENNT_BASE_CONSOLE_EXISTING ((HANDLE)1)
#define OPENNT_BASE_CONSOLE_WOW ((HANDLE)(LONG_PTR)-1)
void OpenNtBaseEncodeCheckCommand(const BASE_API_MSG *,VDM_CHECK *);
BOOL OpenNtBaseDecodeCheckCommand(const VDM_CHECK *,PBASE_API_MSG,STARTUPINFOA *);
void OpenNtBaseCheckResult(const BASE_API_MSG *,VDM_CHECK_RESULT *);
BOOL OpenNtBaseApplyCheckReply(const VDM_CHECK_RESULT *,PBASE_API_MSG);
BOOL OpenNtBaseEncodeGetCommand(const BASE_API_MSG *,VDM_GET *);
DWORD OpenNtBasePrepareGetCommand(const VDM_GET *,PBASE_API_MSG,STARTUPINFOA *,VDM_GET_RESULT *);
void OpenNtBaseFinishGetCommand(const BASE_API_MSG *,VDM_GET_RESULT *);
BOOL OpenNtBaseApplyGetCommand(const VDM_GET_RESULT *,PBASE_API_MSG,uint64_t *);
#endif
