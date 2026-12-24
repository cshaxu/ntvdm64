#pragma once
#include "frontend_session.h"
DWORD frontend_service_start_process(const common_frontend_key *,HANDLE,HANDLE,frontend_base_service *);
DWORD frontend_service_close(frontend_base_service *);
