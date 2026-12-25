#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "compat/include/guest_fs.h"
#include "ntvdm-exe/session/session.h"
#include "ntvdm-exe/softpc/guest_fs_instances.h"

/* Run the current cleanup body with real session/thread providers. External
 * owners are inert here; this fixture isolates failed release bookkeeping. */
static ntvdm_exe_session ntvdm_exe_worker_session;
static int ntvdm_exe_worker_observer, ntvdm_exe_worker_wow_binding;
static void *ntvdm_exe_worker_vm_executor;
static BOOL ntvdm_exe_worker_ccpu_wait, ntvdm_exe_worker_wow_attached;
static BOOL ntvdm_exe_worker_shadow_registry, ntvdm_exe_worker_thread;
static int ntvdm_exe_test_reject_unbind;
static DWORD ntvdm_exe_test_guest_fs_error;
static compat_guest_fs_drives *ntvdm_exe_worker_guest_drives;
static unsigned ntvdm_exe_test_disconnects, ntvdm_exe_test_console_ends, ntvdm_exe_test_drive_closes;
static void ntvdm_exe_dos_observer_stop(void *p) { (void)p; }
static void ntvdm_exe_worker_lifecycle_end(void) {}
static void compat_vm_command_bind(void *a, void *b) { (void)a; (void)b; }
static void ntvdm_exe_mvdm_vm_executor_destroy(void *p) { (void)p; }
static void compat_worker_ccpu_wait_end(void) {}
static int compat_wow_user_session_detach(void *p) { (void)p; return 1; }
static void compat_wow_shadow_registry_shutdown(void) {}
void common_base_srv_client_disconnect_current(void) { ++ntvdm_exe_test_disconnects; }
static void ntvdm_exe_console_client_end(ntvdm_exe_session *s) { ++ntvdm_exe_test_console_ends; s->console_client=NULL; }
static int ntvdm_exe_test_bind_hook(void *p) { (void)p; return 1; }
static int ntvdm_exe_test_unbind_hook(void *p) { (void)p; return !ntvdm_exe_test_reject_unbind; }
DWORD ntvdm_exe_guest_fs_instances_end(ntvdm_exe_fs_retirement mode)
{
    if (mode != NTVDM_EXE_FS_WORKER_FINAL) abort();
    return ntvdm_exe_test_guest_fs_error;
}
void compat_guest_fs_bind(compat_guest_fs_drives *drives) { if (drives) abort(); }
void compat_guest_fs_open_provider(compat_guest_fs_create_fn provider) { if (provider) abort(); }
void compat_guest_fs_drives_close(compat_guest_fs_drives *drives)
{
    if (!drives) return;
    if (drives != ntvdm_exe_worker_guest_drives || ntvdm_exe_worker_session.identity || ntvdm_exe_test_guest_fs_error) abort();
    ++ntvdm_exe_test_drive_closes;
}
#include "standalone-cleanup.inc"

#define NTVDM_EXE_TEST_CHECK(x) do { if (!(x)) { printf("FAIL %d: %s\n",__LINE__,#x); return 1; } } while(0)
static int ntvdm_exe_test_begin(void)
{
    ntvdm_exe_session_initialize(&ntvdm_exe_worker_session, 28);
    ntvdm_exe_test_disconnects=ntvdm_exe_test_console_ends=0;
    return ntvdm_exe_session_activate(&ntvdm_exe_worker_session);
}

int main(void)
{
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_begin());
    NTVDM_EXE_TEST_CHECK(compat_worker_host_thread_register(&ntvdm_exe_worker_session.host_context,ntvdm_exe_test_bind_hook,ntvdm_exe_test_unbind_hook,NULL));
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_session_thread_bind(&ntvdm_exe_worker_session));
    ntvdm_exe_worker_thread=TRUE;
    ntvdm_exe_test_reject_unbind=1;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_standalone_worker_cleanup(7)==ERROR_BUSY);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_worker_thread && ntvdm_exe_session_valid(&ntvdm_exe_worker_session) && ntvdm_exe_worker_session.identity==28);
    NTVDM_EXE_TEST_CHECK(session_thread_current()==&ntvdm_exe_worker_session && !ntvdm_exe_test_disconnects);
    ntvdm_exe_test_reject_unbind=0;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_standalone_worker_cleanup(7)==7);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_worker_thread && !ntvdm_exe_worker_session.identity && !ntvdm_exe_session_valid(&ntvdm_exe_worker_session));
    NTVDM_EXE_TEST_CHECK(!session_thread_current() && ntvdm_exe_test_disconnects==1);

    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_begin() && ntvdm_exe_session_thread_bind(&ntvdm_exe_worker_session));
    /* A binding owned outside worker_thread makes the actual disposer refuse. */
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_standalone_worker_cleanup(9)==ERROR_BUSY);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_session_valid(&ntvdm_exe_worker_session) && ntvdm_exe_worker_session.identity==28);
    NTVDM_EXE_TEST_CHECK(session_thread_unbind(&ntvdm_exe_worker_session));
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_standalone_worker_cleanup(9)==9 && !ntvdm_exe_worker_session.identity);

    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_begin());
    ntvdm_exe_worker_session.console_client=&ntvdm_exe_worker_session;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_standalone_worker_cleanup(11)==11);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_worker_session.identity && ntvdm_exe_test_console_ends==1 && ntvdm_exe_test_disconnects==1);

    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_begin());
    ntvdm_exe_worker_guest_drives=(compat_guest_fs_drives *)&ntvdm_exe_worker_session;
    ntvdm_exe_test_guest_fs_error=ERROR_BUSY;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_standalone_worker_cleanup(17)==ERROR_BUSY);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_worker_guest_drives && ntvdm_exe_session_valid(&ntvdm_exe_worker_session) && ntvdm_exe_worker_session.identity==28);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_disconnects && !ntvdm_exe_test_drive_closes);
    ntvdm_exe_test_guest_fs_error=ERROR_SUCCESS;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_standalone_worker_cleanup(17)==17);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_worker_guest_drives && !ntvdm_exe_worker_session.identity && ntvdm_exe_test_drive_closes==1);

    /* Partial startup / repeated empty cleanup retains the caller's result. */
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_standalone_worker_cleanup(13)==13);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_worker_thread && !ntvdm_exe_worker_session.identity && !ntvdm_exe_session_valid(&ntvdm_exe_worker_session));
    puts("STANDALONE-CLEANUP-PASS unbind-rejection dispose-rejection partial-start retry guest-fs-rejection");
    return 0;
}
