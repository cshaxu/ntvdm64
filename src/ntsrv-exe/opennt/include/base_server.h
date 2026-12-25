#ifndef OPENNT_BASE_SERVER_BINDING_H
#define OPENNT_BASE_SERVER_BINDING_H
#include <nt.h>
#include <ntlpcapi.h>
#include <ntcsrsrv.h>
#include "compat/server/base_server_native_interface.h"
BOOL BaseSrvDOSWorkerWaitPending(HANDLE ConsoleHandle, PBOOL ConsoleRecordExists);
#endif
