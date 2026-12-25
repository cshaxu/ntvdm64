#pragma once
#include "session_service.h"
extern const frontend_base_ops ntcon_exe_frontend_console_ops;
DWORD ntcon_exe_frontend_retire_console(void *,const common_frontend_key *,DWORD);
DWORD ntcon_exe_frontend_prepare_requests(const common_frontend_key *);
