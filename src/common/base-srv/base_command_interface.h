#pragma once
#include "common/protocol/vdm_protocol_interface.h"
#define COMMON_BASE_SRV_CONSOLE_NEW NULL
#define COMMON_BASE_SRV_CONSOLE_EXISTING ((HANDLE)1)
#define COMMON_BASE_SRV_CONSOLE_WOW INVALID_HANDLE_VALUE

void common_base_srv_encode_check_command(const BASE_CHECKVDM_MSG *,VDM_CHECK *);
BOOL common_base_srv_decode_check_command(const VDM_CHECK *,BASE_API_MSG *,STARTUPINFOA *);
void common_base_srv_check_result(const BASE_API_MSG *,VDM_CHECK_RESULT *);
BOOL common_base_srv_apply_check_reply(const VDM_CHECK_RESULT *,BASE_CHECKVDM_MSG *);
BOOL common_base_srv_encode_get_command(const BASE_API_MSG *,VDM_GET *);
DWORD common_base_srv_prepare_get_command(const VDM_GET *,BASE_API_MSG *,STARTUPINFOA *,VDM_GET_RESULT *);
void common_base_srv_finish_get_command(const BASE_API_MSG *,VDM_GET_RESULT *);
BOOL common_base_srv_apply_get_command(const VDM_GET_RESULT *,BASE_API_MSG *,uint64_t *);
