#ifndef OPENNT_BASE_RESERVATION_H
#define OPENNT_BASE_RESERVATION_H
#include <windows.h>
#include <stdint.h>
#include "common/protocol/native_launch_type_interface.h"
#include "compat/server/base_resource_scope_interface.h"
typedef struct OPENNT_BASE_RESERVATIONS OPENNT_BASE_RESERVATIONS;
typedef enum OPENNT_BASE_WORKER_KIND {
    OPENNT_BASE_WORKER_DOS,
    OPENNT_BASE_WORKER_WOW,
    OPENNT_BASE_WORKER_NATIVE,
    OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER
} OPENNT_BASE_WORKER_KIND;
BOOL OpenNtBaseReservationsInitialize(OPENNT_BASE_RESERVATIONS **);
BOOL OpenNtBaseReservationsDestroy(OPENNT_BASE_RESERVATIONS *);
BOOL OpenNtBaseReservationsIsEmpty(OPENNT_BASE_RESERVATIONS *);
DWORD OpenNtBaseReservationCreate(OPENNT_BASE_RESERVATIONS *,DWORD launcher_pid,
    DWORD launcher_generation,ULONG task,HANDLE console,BOOL shared_wow,uint64_t *reservation);
DWORD OpenNtBaseReservationCreateKind(OPENNT_BASE_RESERVATIONS *,DWORD launcher_pid,
    DWORD launcher_generation,ULONG task,HANDLE console,OPENNT_BASE_WORKER_KIND,DWORD native_type,
    uint64_t *reservation);
DWORD OpenNtBaseReservationPrepareWorker(OPENNT_BASE_RESERVATIONS *,uint64_t reservation,
    DWORD launcher_pid,DWORD launcher_generation,HANDLE worker);
DWORD OpenNtBaseReservationClaimWorkerKind(OPENNT_BASE_RESERVATIONS *,DWORD worker_pid,
    DWORD worker_generation,uint64_t *reservation,ULONG *task,HANDLE *console,
    OPENNT_BASE_WORKER_KIND *,DWORD *native_type,HANDLE *worker);
DWORD OpenNtBaseReservationResolveStream(OPENNT_BASE_RESERVATIONS *,uint64_t reservation,
    uint32_t receipt,HANDLE *stream);
compat_server_base_receipt_route OpenNtBaseReservationBorrowStreams(
    OPENNT_BASE_RESERVATIONS *,uint64_t reservation);
DWORD OpenNtBaseReservationRetainWorker(OPENNT_BASE_RESERVATIONS *,uint64_t reservation,
    DWORD launcher_pid,DWORD launcher_generation,HANDLE *worker);
DWORD OpenNtBaseReservationRetainNativeWorker(OPENNT_BASE_RESERVATIONS *,uint64_t reservation,
    DWORD launcher_pid,DWORD launcher_generation,OPENNT_BASE_WORKER_KIND *,DWORD *native_type,
    HANDLE *worker);
DWORD OpenNtBaseReservationRelease(OPENNT_BASE_RESERVATIONS *,uint64_t reservation,
    DWORD launcher_pid,DWORD launcher_generation);
DWORD OpenNtBaseReservationReleaseWorker(OPENNT_BASE_RESERVATIONS *,uint64_t reservation,
    DWORD worker_pid,DWORD worker_generation);
BOOL OpenNtBaseReservationAbandon(OPENNT_BASE_RESERVATIONS *,uint64_t reservation);
void OpenNtBaseReservationCollectAbandoned(OPENNT_BASE_RESERVATIONS *,uint64_t reservation);
#endif
