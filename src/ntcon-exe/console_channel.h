#pragma once
#include "session_service.h"
extern const frontend_base_ops frontend_console_ops;
DWORD frontend_retire_console(void *,const common_frontend_key *,DWORD);
DWORD frontend_prepare_requests(const common_frontend_key *);
