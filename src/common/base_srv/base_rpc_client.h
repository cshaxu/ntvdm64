#pragma once
#include <windows.h>
#include "common/protocol/vdm_protocol.h"
#include "common/protocol/native_launch_type.h"

DWORD OpenNtBaseClientConnectCurrent(void);
DWORD OpenNtBaseClientConnectCurrentTimeout(DWORD milliseconds);
DWORD NtvdmBaseConnectExecution(DWORD milliseconds);
void OpenNtBaseClientDisconnectCurrent(void);
DWORD OpenNtBaseClientFailure(DWORD status);
DWORD OpenNtBaseClientBrokerProcess(HANDLE *owned);
DWORD OpenNtBaseClientWorkerShutdownEvent(HANDLE *owned);
/* The caller borrows these handles until disconnect. Stop drains the callback. */
DWORD OpenNtBaseClientWorkerControls(HANDLE *server,HANDLE *shutdown,HANDLE *console,HANDLE *wow);
DWORD OpenNtBaseClientWatchBroker(void (*lost)(void *),void *state);
void OpenNtBaseClientStopBrokerWatch(void);
DWORD OpenNtBaseClientRequestParticipantExit(void);
DWORD OpenNtBaseClientRequestConsoleExit(void);

DWORD OpenNtBaseClientStartFrontend(uint64_t window,BOOL borrowed,HANDLE *root,HANDLE *capability,HANDLE *restored);
DWORD OpenNtBaseClientWaitFrontendConsoleRestored(void);
DWORD OpenNtBaseClientReportCurrentConsoleMembers(void);
DWORD OpenNtBaseClientRequestFrontend(HANDLE capability);
DWORD OpenNtBaseClientJoinFrontend(HANDLE frontend,HANDLE execution,HANDLE *root,DWORD *generation);
DWORD OpenNtBaseClientAcquireConsoleContext(HANDLE frontend,HANDLE *capability);
DWORD OpenNtBaseClientWorkerFrontendCapability(HANDLE *capability);
DWORD OpenNtBaseClientWaitFrontend(HANDLE *pipe,HANDLE *frontend,DWORD *generation,HANDLE *ready);
DWORD OpenNtBaseClientWorkerIoTransition(DWORD action);
DWORD OpenNtBaseClientWorkerIoCheckpoint(DWORD reason,DWORD request,DWORD *decision);

DWORD OpenNtBaseClientStartNativeWorker(DWORD type,HANDLE *worker);
DWORD OpenNtBaseClientSubmitNativeRequest(DWORD,HANDLE,VDM_NATIVE *,HANDLE *,HANDLE *,DWORD *);
DWORD OpenNtBaseClientFinishNativeRequest(DWORD request,DWORD *exit_code,DWORD *completed);
DWORD OpenNtBaseClientOpenNativeBackend(HANDLE *release);
DWORD OpenNtBaseClientRegisterNativeBackend(HANDLE frontend);
DWORD OpenNtBaseClientBindNativeTarget(DWORD request,HANDLE target,HANDLE receipt);
DWORD OpenNtBaseClientGetNextNativeCommand(VDM_NATIVE *,HANDLE *,HANDLE *,HANDLE *,DWORD *,DWORD *);
DWORD OpenNtBaseClientNativeStartupResult(DWORD generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt);
DWORD OpenNtBaseClientCompleteNativeRequest(DWORD request,DWORD exit_code,DWORD io_error,DWORD flags);

struct compat_console_activation;
typedef DWORD (*opennt_base_console_activate)(struct compat_console_activation *,BOOL);
void OpenNtBaseClientSetCommandBinding(opennt_base_console_activate,struct compat_console_activation *);
DWORD OpenNtBaseClientStartVdmWorker(PCWSTR environment,DWORD characters,DWORD show,HANDLE frontend,HANDLE *worker,HANDLE *parent);
DWORD OpenNtBaseClientObserveDosEvent(const common_dos_observation *,BOOL,HANDLE);
DWORD OpenNtBaseClientWowStartup(HANDLE parent,HANDLE *event,BOOL *started);
DWORD WINAPI OpenNtBaseClientWowStarted(ULONG task);
DWORD WINAPI OpenNtBaseClientBindWowTask(ULONG task,USHORT htask,uint64_t *identity);
DWORD WINAPI OpenNtBaseClientRetireWowTask(uint64_t identity);
DWORD WINAPI OpenNtBaseClientFindWowTask(uint64_t identity,USHORT *htask);
DWORD OpenNtBaseClientTakeWowTaskClose(uint64_t *identity);
DWORD WINAPI OpenNtBaseClientFailWowTaskClose(uint64_t identity);
