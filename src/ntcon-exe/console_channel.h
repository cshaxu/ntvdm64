#pragma once
#include "frontend_session.h"
#include "session_service.h"
struct frontend_session_service {
    frontend_base_service base;
    frontend_session *presentation;
};
extern const frontend_base_ops frontend_console_ops;
DWORD frontend_prepare_requests(void *);
DWORD frontend_retire_console(void *,DWORD);
