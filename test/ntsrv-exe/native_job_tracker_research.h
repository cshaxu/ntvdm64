#ifndef NTSRV_EXE_TEST_NATIVE_JOB_TRACKER_H
#define NTSRV_EXE_TEST_NATIVE_JOB_TRACKER_H
#include <windows.h>

/* Retained S26 research fixture, not linked into NTSRV. Ordinary Job
 * notifications are not guaranteed and this candidate has no connection
 * rundown barrier; it must not provide product completion or readiness. */
typedef struct ntsrv_exe_test_native_job_tracker ntsrv_exe_test_native_job_tracker;
/* owner, worker generation, direct request, Job message, subject PID,
 * observed parent PID, and the Job's suspended direct-root PID. */
typedef void (WINAPI *ntsrv_exe_test_native_job_report)(void *,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD);
DWORD ntsrv_exe_test_native_job_tracker_open(ntsrv_exe_test_native_job_tracker **,
    ntsrv_exe_test_native_job_report);
DWORD ntsrv_exe_test_native_job_tracker_create(ntsrv_exe_test_native_job_tracker *,void *,DWORD,DWORD);
DWORD ntsrv_exe_test_native_job_tracker_assign(ntsrv_exe_test_native_job_tracker *,void *,DWORD,DWORD,HANDLE);
void ntsrv_exe_test_native_job_tracker_discard(ntsrv_exe_test_native_job_tracker *,void *,DWORD,DWORD);
void ntsrv_exe_test_native_job_tracker_close(ntsrv_exe_test_native_job_tracker *);
#endif
