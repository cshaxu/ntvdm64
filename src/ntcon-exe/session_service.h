#include "common/protocol/frontend_instance.h"
#ifndef FRONTEND_SESSION_SERVICE_H
#define FRONTEND_SESSION_SERVICE_H
#include <windows.h>
typedef struct frontend_session_service frontend_session_service;
/* The registered process lends its key and events until service_close joins. */
DWORD frontend_service_start_process(const common_frontend_key *key,HANDLE,HANDLE,HANDLE,frontend_session_service **);
/* Returns only after the native Console has been restored.  A failure leaves
 * the root caller unacknowledged rather than returning it to a half-restored
 * Console. */
DWORD frontend_service_close(frontend_session_service *);
HANDLE frontend_service_thread(frontend_session_service *);
#endif
