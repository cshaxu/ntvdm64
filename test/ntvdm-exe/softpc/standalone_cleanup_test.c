#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "compat/include/guest_fs.h"
#include "ntvdm-exe/session/session.h"
#include "ntvdm-exe/softpc/guest_fs_instances.h"

/* Run the current cleanup body with real session/thread providers. External
 * owners are inert here; this fixture isolates failed release bookkeeping. */
static session worker_session;
static int worker_observer, worker_wow_binding;
static void *worker_vm_executor, *worker_frontends;
static BOOL worker_ccpu_wait, worker_escape, worker_wow_attached, worker_memory;
static BOOL worker_shadow_registry, worker_thread, worker_session_initialized, worker_started;
static int reject_unbind, reject_heap;
static DWORD guest_fs_error;
static compat_guest_drives *worker_guest_drives;
static unsigned disconnects, heap_ends, console_ends, drive_closes;
static void ntvdm_dos_observer_stop(void *p) { (void)p; }
static void ntvdm_worker_lifecycle_end(void) {}
static void mvdm_vm_command_bind(void *a, void *b) { (void)a; (void)b; }
static void mvdm_vm_executor_destroy(void *p) { (void)p; }
static int ntvdm_vm_host_destroy(void *p) { (void)p; return 0; }
static void mvdm_softpc_ccpu_wait_end(void) {}
static int wow_user_session_detach(void *p) { (void)p; return 1; }
static void mvdm_softpc_guest_memory_end(session *s) { session_guest_memory_end(s); }
static void ntvdm_shadow_registry_shutdown(void) {}
static void worker_base_disconnect(void) { ++disconnects; }
static int opennt_base_capture_heap_end(void) { ++heap_ends; return !reject_heap; }
static void ntvdm_console_client_end(session *s) { ++console_ends; s->console_client=NULL; }
static int bind_hook(void *p) { (void)p; return 1; }
static int unbind_hook(void *p) { (void)p; return !reject_unbind; }
DWORD ntvdm_guest_fs_instances_end(ntvdm_fs_retirement mode)
{
    if (mode != NTVDM_FS_WORKER_FINAL) abort();
    return guest_fs_error;
}
void compat_guest_fs_bind(compat_guest_drives *drives) { if (drives) abort(); }
void compat_guest_fs_open_provider(compat_guest_open_provider provider) { if (provider) abort(); }
void compat_guest_drives_close(compat_guest_drives *drives)
{
    if (!drives) return;
    if (drives != worker_guest_drives || worker_session_initialized || guest_fs_error) abort();
    ++drive_closes;
}
#include "standalone-cleanup.inc"

#define CHECK(x) do { if (!(x)) { printf("FAIL %d: %s\n",__LINE__,#x); return 1; } } while(0)
static int begin(void)
{
    session_initialize(&worker_session, 28);
    worker_session_initialized=worker_started=TRUE;
    disconnects=heap_ends=console_ends=0;
    return session_activate(&worker_session);
}

int main(void)
{
    CHECK(begin());
    CHECK(session_register_thread_hook(&worker_session,bind_hook,unbind_hook,NULL));
    CHECK(session_thread_bind(&worker_session));
    worker_thread=TRUE;
    reject_unbind=1;
    CHECK(mvdm_standalone_worker_cleanup(7)==ERROR_BUSY);
    CHECK(worker_thread && worker_session_initialized && worker_started);
    CHECK(session_thread_current()==&worker_session && !disconnects && !heap_ends);
    reject_unbind=0;
    CHECK(mvdm_standalone_worker_cleanup(7)==7);
    CHECK(!worker_thread && !worker_session_initialized && !worker_started);
    CHECK(!session_thread_current() && heap_ends==1);

    CHECK(begin() && session_thread_bind(&worker_session));
    /* A binding owned outside worker_thread makes the actual disposer refuse. */
    CHECK(mvdm_standalone_worker_cleanup(9)==ERROR_BUSY);
    CHECK(worker_session_initialized && worker_started && !heap_ends);
    CHECK(session_thread_unbind(&worker_session));
    CHECK(mvdm_standalone_worker_cleanup(9)==9 && !worker_session_initialized);

    CHECK(begin());
    worker_session.console_client=&worker_session;
    reject_heap=1;
    CHECK(mvdm_standalone_worker_cleanup(11)==ERROR_BUSY);
    CHECK(!worker_session_initialized && worker_started && console_ends==1);
    reject_heap=0;
    CHECK(mvdm_standalone_worker_cleanup(11)==11);
    CHECK(!worker_started && console_ends==1 && heap_ends==2);

    CHECK(begin());
    worker_guest_drives=(compat_guest_drives *)&worker_session;
    guest_fs_error=ERROR_BUSY;
    CHECK(mvdm_standalone_worker_cleanup(17)==ERROR_BUSY);
    CHECK(worker_guest_drives && worker_session_initialized && worker_started);
    CHECK(!disconnects && !heap_ends && !drive_closes);
    guest_fs_error=ERROR_SUCCESS;
    CHECK(mvdm_standalone_worker_cleanup(17)==17);
    CHECK(!worker_guest_drives && !worker_started && drive_closes==1);

    /* Partial startup / repeated empty cleanup retains the caller's result. */
    CHECK(mvdm_standalone_worker_cleanup(13)==13);
    CHECK(!worker_thread && !worker_session_initialized && !worker_started);
    puts("STANDALONE-CLEANUP-PASS unbind-rejection dispose-rejection heap-rejection partial-start retry guest-fs-rejection");
    return 0;
}
