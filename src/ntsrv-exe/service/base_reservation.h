#ifndef NTSRV_EXE_BASE_RESERVATION_H
#define NTSRV_EXE_BASE_RESERVATION_H
#include <windows.h>
#include <stdint.h>
#include "common/protocol/native_launch_type_interface.h"
#include "compat/server/base_resource_scope_interface.h"
typedef struct ntsrv_exe_base_reservations ntsrv_exe_base_reservations;
typedef enum ntsrv_exe_base_worker_kind {
    NTSRV_EXE_BASE_WORKER_DOS,
    NTSRV_EXE_BASE_WORKER_WOW,
    NTSRV_EXE_BASE_WORKER_NATIVE,
    NTSRV_EXE_BASE_WORKER_NATIVE_GUI_LAUNCHER
} ntsrv_exe_base_worker_kind;
BOOL ntsrv_exe_base_reservations_initialize(ntsrv_exe_base_reservations **);
BOOL ntsrv_exe_base_reservations_destroy(ntsrv_exe_base_reservations *);
BOOL ntsrv_exe_base_reservations_is_empty(ntsrv_exe_base_reservations *);
DWORD ntsrv_exe_base_reservation_create(ntsrv_exe_base_reservations *,DWORD launcher_pid,
    DWORD launcher_generation,ULONG task,HANDLE console,BOOL shared_wow,uint64_t *reservation);
DWORD ntsrv_exe_base_reservation_create_kind(ntsrv_exe_base_reservations *,DWORD launcher_pid,
    DWORD launcher_generation,ULONG task,HANDLE console,ntsrv_exe_base_worker_kind,DWORD native_type,
    uint64_t *reservation);
DWORD ntsrv_exe_base_reservation_prepare_worker(ntsrv_exe_base_reservations *,uint64_t reservation,
    DWORD launcher_pid,DWORD launcher_generation,HANDLE worker);
DWORD ntsrv_exe_base_reservation_claim_worker_kind(ntsrv_exe_base_reservations *,DWORD worker_pid,
    DWORD worker_generation,uint64_t *reservation,ULONG *task,HANDLE *console,
    ntsrv_exe_base_worker_kind *,DWORD *native_type,HANDLE *worker);
DWORD ntsrv_exe_base_reservation_resolve_stream(ntsrv_exe_base_reservations *,uint64_t reservation,
    uint32_t receipt,HANDLE *stream);
compat_server_base_receipt_route ntsrv_exe_base_reservation_borrow_streams(
    ntsrv_exe_base_reservations *,uint64_t reservation);
DWORD ntsrv_exe_base_reservation_retain_worker(ntsrv_exe_base_reservations *,uint64_t reservation,
    DWORD launcher_pid,DWORD launcher_generation,HANDLE *worker);
DWORD ntsrv_exe_base_reservation_retain_native_worker(ntsrv_exe_base_reservations *,uint64_t reservation,
    DWORD launcher_pid,DWORD launcher_generation,ntsrv_exe_base_worker_kind *,DWORD *native_type,
    HANDLE *worker);
DWORD ntsrv_exe_base_reservation_release(ntsrv_exe_base_reservations *,uint64_t reservation,
    DWORD launcher_pid,DWORD launcher_generation);
DWORD ntsrv_exe_base_reservation_release_worker(ntsrv_exe_base_reservations *,uint64_t reservation,
    DWORD worker_pid,DWORD worker_generation);
BOOL ntsrv_exe_base_reservation_abandon(ntsrv_exe_base_reservations *,uint64_t reservation);
void ntsrv_exe_base_reservation_collect_abandoned(ntsrv_exe_base_reservations *,uint64_t reservation);
#endif
