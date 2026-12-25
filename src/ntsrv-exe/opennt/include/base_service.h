#ifndef OPENNT_BASE_SERVICE_H
#define OPENNT_BASE_SERVICE_H
#include <windows.h>
#include <stdint.h>
#include "common/protocol/frontend_instance_interface.h"
#include "common/protocol/management_interface.h"
#include "common/protocol/frontend_protocol_interface.h"
#include "common/protocol/task_trace_interface.h"
#include "common/protocol/vdm_protocol_interface.h"
#include "common/protocol/native_launch_type_interface.h"
#include "common/codec/native_launch_interface.h"
typedef struct OPENNT_BASE_SERVICE OPENNT_BASE_SERVICE;
typedef struct OPENNT_BASE_CONNECTION OPENNT_BASE_CONNECTION;
DWORD OpenNtBaseServiceObserveDosEvent(OPENNT_BASE_CONNECTION *,DWORD,DWORD,
    const common_dos_observation *,BOOL);
DWORD OpenNtBaseServiceWorkerIoTransition(OPENNT_BASE_CONNECTION *,DWORD,DWORD,DWORD);
DWORD OpenNtBaseServiceWorkerIoCheckpoint(OPENNT_BASE_CONNECTION *,DWORD,DWORD,DWORD,DWORD,DWORD *);
DWORD OpenNtBaseServiceStartNativeWorker(OPENNT_BASE_CONNECTION *,DWORD,DWORD,DWORD native_type,HANDLE *);
DWORD OpenNtBaseServiceSubmitNativeRequest(OPENNT_BASE_CONNECTION *,DWORD,DWORD,DWORD,HANDLE,
    VDM_NATIVE *,HANDLE *,HANDLE *,DWORD *);
DWORD OpenNtBaseServiceFinishNativeRequest(OPENNT_BASE_CONNECTION *,DWORD,DWORD,DWORD,DWORD *,DWORD *);
typedef void (WINAPI *OPENNT_BASE_EMPTY_NOTIFY)(void *);
#define OPENNT_BASE_WORKER_IMAGE_CHARS 260u
typedef DTASKMGR_KEY OPENNT_BASE_MANAGEMENT_KEY;
typedef DTASKMGR_WORKER OPENNT_BASE_WORKER_INFO;
OPENNT_BASE_SERVICE *OpenNtBaseServiceStart(void);
BOOL OpenNtBaseServiceStop(OPENNT_BASE_SERVICE *);
BOOL OpenNtBaseServiceConfigureEmptyNotify(OPENNT_BASE_SERVICE *,OPENNT_BASE_EMPTY_NOTIFY,void *);
BOOL OpenNtBaseServiceIsEmpty(OPENNT_BASE_SERVICE *);
HANDLE OpenNtBaseServiceFrontendLifetimeChanged(OPENNT_BASE_SERVICE *);
DWORD OpenNtBaseServiceRequestParticipantExit(OPENNT_BASE_CONNECTION *,DWORD,DWORD,DWORD);
DWORD OpenNtBaseServiceWorkerIoReleaseEvent(OPENNT_BASE_CONNECTION *,DWORD,DWORD,HANDLE *);
DWORD OpenNtBaseServiceReconcileFrontends(OPENNT_BASE_SERVICE *);
DWORD OpenNtBaseServiceSnapshotCopy(OPENNT_BASE_SERVICE *,uint64_t *epoch,
    OPENNT_BASE_WORKER_INFO **entries,uint32_t *count);
DWORD OpenNtBaseServiceTaskTrace(OPENNT_BASE_SERVICE *,
    const OPENNT_BASE_MANAGEMENT_KEY *,uint32_t *coverage,
    common_protocol_task_trace_node **entries,uint32_t *count);
DWORD OpenNtBaseServiceObserveNativeCreation(OPENNT_BASE_SERVICE *,HANDLE reporter,
    HANDLE child,DWORD creation_flags);
DWORD OpenNtBaseServiceCloseManagementNode(OPENNT_BASE_SERVICE *,
    const OPENNT_BASE_MANAGEMENT_KEY *);
DWORD OpenNtBaseServiceConnect(OPENNT_BASE_SERVICE *,HANDLE,OPENNT_BASE_CONNECTION **,DWORD *);
DWORD OpenNtBaseServiceConnectionControls(OPENNT_BASE_CONNECTION *,DWORD,DWORD,HANDLE *,HANDLE *,HANDLE *);
DWORD OpenNtBaseServiceBindWowTask(OPENNT_BASE_CONNECTION *,DWORD,DWORD,ULONG,USHORT,uint64_t *);
DWORD OpenNtBaseServiceRetireWowTask(OPENNT_BASE_CONNECTION *,DWORD,DWORD,uint64_t);
DWORD OpenNtBaseServiceTakeWowTaskClose(OPENNT_BASE_CONNECTION *,DWORD,DWORD,uint64_t *);
DWORD OpenNtBaseServiceFailWowTaskClose(OPENNT_BASE_CONNECTION *,DWORD,DWORD,uint64_t);
DWORD OpenNtBaseServiceReportConsoleMembers(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,DWORD count,const DWORD *members);
DWORD OpenNtBaseServiceCreateNativeReservation(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,DWORD native_type,uint64_t *reservation);
DWORD OpenNtBaseServiceSelectNativeWorker(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE *worker);
DWORD OpenNtBaseServiceDisconnect(OPENNT_BASE_CONNECTION *);
BOOL OpenNtBaseServicePeer(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation);
DWORD OpenNtBaseServiceRetainPeer(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,HANDLE *);
DWORD OpenNtBaseServiceStartFrontend(OPENNT_BASE_CONNECTION *,DWORD,DWORD,
    uint64_t,BOOL,HANDLE *,HANDLE *,HANDLE *);
DWORD OpenNtBaseServiceWaitFrontendConsoleRestored(OPENNT_BASE_CONNECTION *,DWORD,DWORD);
DWORD OpenNtBaseServiceFrontendConsoleRestored(OPENNT_BASE_CONNECTION *,DWORD,DWORD);
DWORD OpenNtBaseServiceFrontendCloseQuiesced(OPENNT_BASE_CONNECTION *,DWORD,DWORD);
DWORD OpenNtBaseServiceFrontendStartupResult(OPENNT_BASE_CONNECTION *,DWORD,DWORD,HANDLE,DWORD);
DWORD OpenNtBaseServiceRegisterFrontendRoot(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE capability,common_frontend_key *,HANDLE *);
DWORD OpenNtBaseServiceAcquireFrontendRoot(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,uint64_t console_window,DWORD *create_root,HANDLE *root,
    HANDLE *capability,HANDLE *restored);
DWORD OpenNtBaseServiceCancelFrontendRootReservation(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation);
DWORD OpenNtBaseServiceRegisterFrontendLease(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,uint64_t console_window,DWORD creator_pid,BOOL borrowed,
    HANDLE restored);
DWORD OpenNtBaseServiceFrontendJoinCandidate(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,DWORD *nonce,DWORD *candidate_pid);
DWORD OpenNtBaseServiceFrontendJoinDecision(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,DWORD nonce,BOOL same_console);
DWORD OpenNtBaseServiceFrontendLeaseReady(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation);
DWORD OpenNtBaseServiceJoinFrontend(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE capability,HANDLE execution,HANDLE *root,DWORD *root_generation);
DWORD OpenNtBaseServiceRegisterNativeBackend(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE frontend);
DWORD OpenNtBaseServiceCompleteNativeRequest(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    DWORD request,DWORD exit_code,DWORD io_error,DWORD io_flags);
DWORD OpenNtBaseServiceBindNativeTarget(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    DWORD request,HANDLE target,HANDLE receipt);
DWORD OpenNtBaseServiceAcquireConsoleContext(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE frontend,HANDLE *capability);
DWORD OpenNtBaseServiceWorkerFrontendCapability(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE *capability);
DWORD OpenNtBaseServiceGetNextNativeCommand(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,VDM_NATIVE *start,HANDLE *caller_process,HANDLE *execution,HANDLE *frontend,DWORD *request,DWORD *caller_generation);
DWORD OpenNtBaseServiceNativeStartupResult(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    DWORD caller_generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt);
DWORD OpenNtBaseServiceRequestFrontend(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE capability);
DWORD OpenNtBaseServiceFrontendUsage(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,DWORD *pending,DWORD *tasks);
DWORD OpenNtBaseServiceRetireWorkerlessFrontend(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,DWORD *retired);
DWORD OpenNtBaseServiceRetainCommandWorker(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE *worker);
DWORD OpenNtBaseServiceRetainNativeCommandWorker(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE *worker);
DWORD OpenNtBaseServiceAttachFrontend(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE pipe,HANDLE ready);
DWORD OpenNtBaseServiceTakeFrontend(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE *pipe,HANDLE *frontend,DWORD *frontend_generation,HANDLE *ready);
DWORD OpenNtBaseServiceWaitFrontend(OPENNT_BASE_CONNECTION *,DWORD pid,
    DWORD generation,HANDLE *pipe,HANDLE *frontend,DWORD *frontend_generation,HANDLE *ready);
DWORD OpenNtBaseServiceFirst(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,DWORD *);
DWORD OpenNtBaseServiceRegisterWowExec(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,DWORD window);
DWORD OpenNtBaseServiceWowStarted(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,ULONG task);
DWORD OpenNtBaseServiceWowStartup(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    DWORD parent_receipt,HANDLE *event,BOOL *started);
DWORD OpenNtBaseServiceCreateReservation(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    ULONG task,uint64_t *reservation);
DWORD OpenNtBaseServicePrepareWorker(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    uint64_t reservation,HANDLE worker);
DWORD OpenNtBaseServiceReleaseReservation(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    uint64_t reservation);
BOOL OpenNtBaseServiceWorkerReservation(OPENNT_BASE_CONNECTION *,uint64_t *reservation,
    ULONG *task,HANDLE *console);
DWORD OpenNtBaseServiceCheck(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    VDM_CHECK *input,HANDLE *streams,VDM_CHECK_RESULT *output,HANDLE *parent_event,uint32_t *parent_receipt);
DWORD OpenNtBaseServiceUpdate(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    DWORD binary,DWORD task,WORD undo_state,HANDLE *parent_event,uint32_t *parent_receipt);
DWORD OpenNtBaseServiceExitCode(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    uint32_t parent_receipt,DWORD *exit_code);
DWORD OpenNtBaseServiceReenter(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    uint32_t increment);
DWORD OpenNtBaseServiceGet(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    VDM_GET *input,VDM_GET_RESULT *output,HANDLE *wait_event,
    HANDLE standard[3],ULONG *standard_count);
DWORD OpenNtBaseServiceExit(OPENNT_BASE_CONNECTION *,DWORD pid,DWORD generation,
    BOOL is_wow,ULONG wow_task,BOOL *close_worker_wait);
DWORD OpenNtBaseServiceStartVdmWorker(OPENNT_BASE_CONNECTION *,DWORD,DWORD,
    DWORD,const WCHAR *,DWORD,HANDLE,HANDLE *,HANDLE *,DWORD *);
DWORD OpenNtBaseServiceRegisterEmbeddedFrontend(OPENNT_BASE_CONNECTION *,DWORD,DWORD,
    const common_protocol_frontend_location *,common_frontend_key *,HANDLE *,HANDLE *);
DWORD OpenNtBaseServiceValidateNativeFrontend(OPENNT_BASE_CONNECTION *,DWORD,DWORD,const common_frontend_key *);
DWORD OpenNtBaseServiceFrontendIoDisconnectedInstance(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key);
DWORD OpenNtBaseServiceFrontendRequestInstance(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key,DWORD *request,HANDLE *worker);
DWORD OpenNtBaseServiceAttachFrontendRequestInstance(OPENNT_BASE_CONNECTION *connection,DWORD pid,
    DWORD generation,const common_frontend_key *key,DWORD request,HANDLE pipe,HANDLE ready);
DWORD OpenNtBaseServiceCloseFrontendInstance(OPENNT_BASE_CONNECTION *,DWORD,DWORD,const common_frontend_key *);
DWORD OpenNtBaseServiceRetireFrontendInstance(OPENNT_BASE_CONNECTION *,DWORD,DWORD,const common_frontend_key *,DWORD *);
DWORD OpenNtBaseServiceUnregisterFrontendInstance(OPENNT_BASE_CONNECTION *,DWORD,DWORD,const common_frontend_key *);
#endif
