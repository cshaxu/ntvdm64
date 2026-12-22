#pragma once
#include <windows.h>
#include <stdint.h>
#include "common/protocol/vdm_protocol.h"
#include "common/protocol/native_launch_type.h"

/* Process connection. Only startup supplies a finite shared deadline. */
DWORD OpenNtBaseClientConnectCurrent(void);
DWORD OpenNtBaseClientConnectCurrentTimeout(DWORD milliseconds);
DWORD NtvdmBaseConnectExecution(DWORD milliseconds);
DWORD OpenNtBaseClientFailure(DWORD error);
void OpenNtBaseClientDisconnectCurrent(void);
DWORD OpenNtBaseClientBrokerProcess(HANDLE *server);
DWORD OpenNtBaseClientWorkerShutdownEvent(HANDLE *shutdown);
/* Borrowed until disconnect. Join the watch before freeing callback state. */
DWORD OpenNtBaseClientWorkerControls(HANDLE *server,HANDLE *shutdown,HANDLE *console,HANDLE *wow);
DWORD OpenNtBaseClientWatchBroker(void (*lost)(void *),void *context);
void OpenNtBaseClientStopBrokerWatch(void);
DWORD OpenNtBaseClientRequestParticipantExit(void);
DWORD OpenNtBaseClientRequestConsoleExit(void);

/* NTSRV owns lease completion, including failure and nested launches. */
DWORD OpenNtBaseClientStartFrontend(uint64_t window,BOOL borrowed,HANDLE *root,HANDLE *capability,HANDLE *restored);
DWORD OpenNtBaseClientWaitFrontendConsoleRestored(void);
DWORD OpenNtBaseClientReportCurrentConsoleMembers(void);
DWORD OpenNtBaseClientRequestFrontend(HANDLE capability);
DWORD OpenNtBaseClientRetainFrontendRoot(HANDLE capability,HANDLE *root,DWORD *generation);
DWORD OpenNtBaseClientAcquireConsoleContext(HANDLE frontend,HANDLE *capability);
DWORD OpenNtBaseClientBindConsoleContext(HANDLE capability);
DWORD OpenNtBaseClientWorkerFrontendCapability(HANDLE *capability);
DWORD OpenNtBaseClientWaitFrontend(HANDLE *pipe,HANDLE *frontend,DWORD *generation,HANDLE *ready);
DWORD OpenNtBaseClientWorkerIoTransition(DWORD action);
DWORD OpenNtBaseClientWorkerIoCheckpoint(DWORD reason,DWORD request,DWORD *decision);

DWORD OpenNtBaseClientStartNativeWorker(DWORD native_type,HANDLE *worker);
DWORD OpenNtBaseClientSubmitNativeRequest(DWORD,HANDLE,VDM_NATIVE *,HANDLE *,HANDLE *,DWORD *);
DWORD OpenNtBaseClientFinishNativeRequest(DWORD,DWORD *,DWORD *);
DWORD OpenNtBaseClientOpenNativeBackend(HANDLE *release);
DWORD OpenNtBaseClientRegisterNativeBackend(HANDLE frontend);
DWORD OpenNtBaseClientBindNativeTarget(DWORD request,HANDLE target,HANDLE receipt);
DWORD OpenNtBaseClientGetNextNativeCommand(VDM_NATIVE *start,HANDLE *caller,HANDLE *execution,
    HANDLE *frontend,DWORD *request,DWORD *caller_generation);
DWORD OpenNtBaseClientNativeStartupResult(DWORD generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt);
DWORD OpenNtBaseClientCompleteNativeRequest(DWORD request,DWORD exit_code,DWORD io_error,DWORD io_flags);

struct compat_console_activation;
typedef DWORD (*opennt_base_console_activate)(struct compat_console_activation *,BOOL);
void OpenNtBaseClientSetCommandBinding(opennt_base_console_activate,struct compat_console_activation *);
DWORD OpenNtBaseClientStartVdmWorker(PCWSTR environment,DWORD characters,DWORD show,
    HANDLE frontend,HANDLE *worker,HANDLE *parent);
DWORD OpenNtBaseClientObserveDosEvent(const common_dos_observation *,BOOL,HANDLE);
DWORD OpenNtBaseClientWowStartup(HANDLE parent,HANDLE *event,BOOL *started);
DWORD WINAPI OpenNtBaseClientWowStarted(ULONG task);
DWORD WINAPI OpenNtBaseClientBindWowTask(ULONG task,USHORT htask,uint64_t *identity);
DWORD WINAPI OpenNtBaseClientRetireWowTask(uint64_t identity);
DWORD WINAPI OpenNtBaseClientFindWowTask(uint64_t identity,USHORT *htask);
DWORD OpenNtBaseClientTakeWowTaskClose(uint64_t *identity);
DWORD WINAPI OpenNtBaseClientFailWowTaskClose(uint64_t identity);
