#pragma once
#include "common/protocol/vdm_protocol.h"
#define OPENNT_BASE_CONSOLE_NEW NULL
#define OPENNT_BASE_CONSOLE_EXISTING ((HANDLE)1)
#define OPENNT_BASE_CONSOLE_WOW INVALID_HANDLE_VALUE

void OpenNtBaseEncodeCheckCommand(const BASE_CHECKVDM_MSG *,VDM_CHECK *);
BOOL OpenNtBaseDecodeCheckCommand(const VDM_CHECK *,BASE_API_MSG *,STARTUPINFOA *);
void OpenNtBaseCheckResult(const BASE_API_MSG *,VDM_CHECK_RESULT *);
BOOL OpenNtBaseApplyCheckReply(const VDM_CHECK_RESULT *,BASE_CHECKVDM_MSG *);
BOOL OpenNtBaseEncodeGetCommand(const BASE_API_MSG *,VDM_GET *);
DWORD OpenNtBasePrepareGetCommand(const VDM_GET *,BASE_API_MSG *,STARTUPINFOA *,VDM_GET_RESULT *);
void OpenNtBaseFinishGetCommand(const BASE_API_MSG *,VDM_GET_RESULT *);
BOOL OpenNtBaseApplyGetCommand(const VDM_GET_RESULT *,BASE_API_MSG *,uint64_t *);
