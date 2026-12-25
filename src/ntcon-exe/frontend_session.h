#pragma once
#include "frontend-base/service_interface.h"

typedef struct frontend_session frontend_session;
DWORD frontend_session_create(frontend_session **out);
HANDLE frontend_session_ready(frontend_session *session);
DWORD frontend_session_retire(frontend_session *session,BOOL park);
DWORD frontend_session_destroy(frontend_session *session);
