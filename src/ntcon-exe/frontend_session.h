#pragma once
#include "frontend-base/channel.h"
typedef struct frontend_session frontend_session;
DWORD frontend_session_create(frontend_session **);
DWORD frontend_session_destroy(frontend_session *);
void frontend_session_cancel(frontend_session *);
DWORD frontend_session_park(frontend_session *);
DWORD frontend_session_return_console(frontend_session *);
HANDLE frontend_session_ready(frontend_session *);
