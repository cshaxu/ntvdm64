#pragma once
#include "frontend_session.h"
DWORD ntcon_exe_frontend_service_start_process(const common_frontend_key *,HANDLE,HANDLE,frontend_base_service *);
DWORD ntcon_exe_frontend_service_close(frontend_base_service *);
