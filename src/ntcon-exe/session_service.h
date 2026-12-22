#pragma once
#include "common/protocol/frontend_instance.h"
#include <windows.h>
typedef struct frontend_session_service frontend_session_service;
DWORD frontend_service_start_process(const common_frontend_key *key,HANDLE,HANDLE,frontend_session_service **);
DWORD frontend_service_close(frontend_session_service *);
HANDLE frontend_service_thread(frontend_session_service *);
