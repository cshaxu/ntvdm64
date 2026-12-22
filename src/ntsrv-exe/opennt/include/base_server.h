#ifndef OPENNT_BASE_SERVER_BINDING_H
#define OPENNT_BASE_SERVER_BINDING_H
#include <nt.h>
#include <ntlpcapi.h>
#include <ntcsrsrv.h>
#include "compat/include/base_server_native.h"
BOOL BaseSrvDOSWorkerWaitPending(HANDLE ConsoleHandle, PBOOL ConsoleRecordExists);
#endif
