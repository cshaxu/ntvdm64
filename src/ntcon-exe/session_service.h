#pragma once
#include "frontend_session.h"
typedef struct frontend_session_service {
    frontend_base_service base;
    frontend_session *presentation;
} frontend_session_service;
DWORD frontend_service_start_process(const common_frontend_key *,HANDLE,HANDLE,frontend_session_service *);
DWORD frontend_service_close(frontend_session_service *);
