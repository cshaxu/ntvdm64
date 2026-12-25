#pragma once
#include "frontend-base/service_interface.h"

typedef struct ntcon_exe_frontend_session ntcon_exe_frontend_session;
DWORD ntcon_exe_frontend_session_create(ntcon_exe_frontend_session **out);
HANDLE ntcon_exe_frontend_session_ready(ntcon_exe_frontend_session *session);
DWORD ntcon_exe_frontend_session_retire(ntcon_exe_frontend_session *session,BOOL park);
DWORD ntcon_exe_frontend_session_destroy(ntcon_exe_frontend_session *session);
