/* Cross-component thread startup, ownership and final release. */
#include <windows.h>
#include "compat/runtime/thread_lifecycle_interface.h"
#include <stdio.h>
#include <string.h>

#include "compat/include/thread_start_compat.h"
#include "ntvdm-exe/session/session.h"

static DWORD __cdecl bound_worker(LPVOID parameter)
{
    ntvdm_exe_session *expected = (ntvdm_exe_session *)parameter;
    return session_thread_current() == expected ? 0u : 1u;
}

static ntvdm_exe_session *expected_owner;
static LONG void_errors, released, terminal_releases;
static DWORD WINAPI bound_winapi_worker(LPVOID parameter)
{
    return bound_worker(parameter);
}
static VOID __cdecl bound_parameter_worker(LPVOID parameter)
{
    if (parameter != expected_owner || session_thread_current() != expected_owner)
        InterlockedIncrement(&void_errors);
}
static DWORD WINAPI explicit_exit_worker(LPVOID parameter)
{
    compat_runtime_exit_thread(bound_worker(parameter));
    return 99; /* A native exit must not return. */
}

static int reject_unbind, reject_bind;
static LONG cpu_releases, cpu_order_errors;
/* The selected original exit body calls this witness at the CPU release
 * boundary. CPU allocation and list cleanup are exercised separately. */
void __cdecl ccpu386exitthread(void)
{
    if (session_thread_current() != expected_owner || released != 5 ||
            terminal_releases != released ||
            compat_worker_host_thread_is_finishing()) InterlockedIncrement(&cpu_order_errors);
    InterlockedIncrement(&cpu_releases);
}
#define CCPU 1
#include "softpc_thread_exit.inc"
#undef CCPU

static DWORD WINAPI cpu_exit_worker(LPVOID parameter)
{
    host_ExitThread(bound_worker(parameter));
    return 99;
}
static int bind_hook(void *context) { (void)context; return !reject_bind; }
static int unbind_hook(void *context)
{
    (void)context;
    if (reject_unbind == 2) {
        RaiseException(0xe0447003, 0, 0, NULL);
        return 0;
    }
    if (reject_unbind) { SetLastError(ERROR_BUSY); return 0; }
    if (compat_worker_host_thread_is_finishing()) InterlockedIncrement(&terminal_releases);
    InterlockedIncrement(&released);
    return 1;
}

static int verify_rejected_exit(void)
{
    char path[MAX_PATH], command[MAX_PATH + 32];
    STARTUPINFOA startup = {sizeof(startup)};
    PROCESS_INFORMATION process = {0};
    DWORD code = 0;
    if (!GetModuleFileNameA(NULL, path, sizeof(path))) return 10;
    if (sprintf_s(command, sizeof(command), "\"%s\" --reject", path) < 0) return 11;
    if (!CreateProcessA(path, command, NULL, NULL, FALSE, CREATE_NO_WINDOW,
            NULL, NULL, &startup, &process)) return 12;
    if (WaitForSingleObject(process.hProcess, 5000) != WAIT_OBJECT_0) {
        TerminateProcess(process.hProcess, 99); /* Only this owned child. */
        WaitForSingleObject(process.hProcess, 5000);
        CloseHandle(process.hThread); CloseHandle(process.hProcess);
        return 13;
    }
    if (!GetExitCodeProcess(process.hProcess, &code)) code = 0;
    CloseHandle(process.hThread); CloseHandle(process.hProcess);
    return code == 0xc0000420 ? 0 : 14;
}


/* The composing owner retains its storage through native join, including the
 * interval before a suspended child's binding exists. Count is not a join. */
static int suspended_owner_contract(void)
{
    ntvdm_exe_session instance;
    HANDLE child;
    DWORD result;
    ntvdm_exe_session_initialize(&instance, 491u);
    if (!ntvdm_exe_session_activate(&instance) || !ntvdm_exe_session_thread_bind(&instance)) return 1;
    child = compat_runtime_create_cdecl_thread_named(NULL, 0, bound_worker, &instance,
        CREATE_SUSPENDED, NULL, "fixture-suspended-owner");
    if (!child) return 2;
    if (!session_thread_unbind(&instance)) return 3;
    if (!ntvdm_exe_session_valid(&instance) || compat_worker_host_thread_count(&instance.host_context))
        return 4;
    /* Deliberately do not dispose: the owner still holds an unjoined child. */
    if (ResumeThread(child) == (DWORD)-1 ||
        WaitForSingleObject(child, 5000) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(child, &result) || result) return 5;
    CloseHandle(child);
    if (!ntvdm_exe_session_valid(&instance) || compat_worker_host_thread_count(&instance.host_context) ||
        !ntvdm_exe_session_dispose_with_reason(&instance,NULL,NULL)) return 6;
    puts("THREAD_SUSPENDED_OWNER pending_binding=0 retained_until_join=1 child_bound=1 retired=1");
    return 0;
}

int main(int argc, char **argv)
{
    ntvdm_exe_session instance;
    HANDLE thread;
    DWORD exit_code = 0u;
    unsigned kind;

    reject_unbind = argc == 2 && strcmp(argv[1], "--reject") == 0;
    if (reject_unbind) SetErrorMode(SEM_NOGPFAULTERRORBOX | SEM_FAILCRITICALERRORS);
    if (!compat_runtime_thread_initialize()) return 90;
    ntvdm_exe_session_initialize(&instance, 1u);
    if (!ntvdm_exe_session_activate(&instance)) return 1;
    if (!compat_worker_host_thread_register(&instance.host_context, bind_hook, unbind_hook, NULL)) return 5;
    if (!ntvdm_exe_session_thread_bind(&instance)) return 1;
    expected_owner = &instance;
    /* Current product has one registered WOW hook. Its bind rejection must
     * fully roll back before each original entry returns from its host thread.
     * No multi-hook hypothetical is promoted to a production failure. */
    reject_bind = 1;
    for (kind = 0; kind != 4; ++kind) {
        switch (kind) {
        case 0: thread = compat_runtime_create_cdecl_thread_named(NULL, 0u, bound_worker,
            &instance, 0u, NULL, NULL); break;
        case 1: thread = compat_runtime_create_winapi_thread_named(NULL, 0u,
            bound_winapi_worker, &instance, 0u, NULL, "fixture-rejected-start"); break;
        case 2: thread = compat_runtime_create_void_cdecl_parameter_thread_named(NULL, 0u,
            bound_parameter_worker, &instance, 0u, NULL, "fixture-parameter"); break;
        default: thread = opennt_create_void_cdecl_parameter_thread(NULL, 0u,
            bound_parameter_worker, &instance, 0u, NULL); break;
        }
        if (!thread || WaitForSingleObject(thread,5000) != WAIT_OBJECT_0 ||
            !GetExitCodeThread(thread,&exit_code) || exit_code != ERROR_INVALID_STATE)
            return 20;
        CloseHandle(thread);
        if (!ntvdm_exe_session_valid(&instance) || compat_worker_host_thread_count(&instance.host_context) != 1 || released || terminal_releases ||
            session_thread_current() != &instance) return 21;
    }
    reject_bind = 0;
    puts("THREAD_START_ROLLBACK rejected=4 owner_count=1 no_worker_entry=1");
    for (kind = 0; kind != 5; ++kind) {
        switch (kind) {
        case 0: thread = compat_runtime_create_cdecl_thread_named(NULL, 0u, bound_worker,
            &instance, 0u, NULL, NULL); break;
        case 1: thread = compat_runtime_create_winapi_thread_named(NULL, 0u,
            bound_winapi_worker, &instance, 0u, NULL, "fixture-winapi"); break;
        case 2: thread = compat_runtime_create_void_cdecl_parameter_thread_named(NULL, 0u,
            bound_parameter_worker, &instance, 0u, NULL, "fixture-parameter"); break;
        case 3: thread = opennt_create_void_cdecl_parameter_thread(NULL, 0u,
            bound_parameter_worker, &instance, 0u, NULL); break;
        default: thread = compat_runtime_create_winapi_thread_named(NULL, 0u,
            explicit_exit_worker, &instance, 0u, NULL, "fixture-exit"); break;
        }
        if (thread == NULL) return 2;
        if (WaitForSingleObject(thread, 5000u) != WAIT_OBJECT_0 ||
            !GetExitCodeThread(thread, &exit_code) || exit_code != 0u) return 3;
        CloseHandle(thread);
        if (void_errors || released != (LONG)kind + 1 ||
                terminal_releases != released || compat_worker_host_thread_is_finishing() ||
                session_thread_current() != &instance) return 7;
    }
    thread = compat_runtime_create_winapi_thread_named(NULL,0,cpu_exit_worker,&instance,
        0,NULL,"fixture-original-cpu-exit");
    if (!thread || WaitForSingleObject(thread,5000) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(thread,&exit_code) || exit_code || cpu_order_errors ||
        cpu_releases != 1 || released != 6 || terminal_releases != 6) return 22;
    CloseHandle(thread);
    puts("THREAD_CPU_EXIT original_exit_body=1 cpu_before_unbind=1 once=1");
    /* A refused finish must retain the binding but clear its dynamic intent;
     * the same owner can still perform an ordinary retryable detach. */
    reject_unbind = 1;
    if (session_thread_finish(&instance) || compat_worker_host_thread_is_finishing() ||
            session_thread_current() != &instance) return 8;
    reject_unbind = 2;
    __try {
        (void)session_thread_finish(&instance);
        return 15;
    } __except (GetExceptionCode() == 0xe0447003 ?
            EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        if (compat_worker_host_thread_is_finishing() ||
                session_thread_current() != &instance) return 16;
    }
    reject_unbind = 0;
    if (!session_thread_unbind(&instance) || !ntvdm_exe_session_dispose_with_reason(&instance,NULL,NULL)) return 4;
    if (terminal_releases != 6 || released != 7 ||
            compat_worker_host_thread_is_finishing()) return 9;
    if (verify_rejected_exit()) return 6;
    if (suspended_owner_contract()) return 96;
    puts("THREAD_TERMINAL_UNBIND normal=5 once=1 rejected_exit=c0000420");
    puts("THREAD_TERMINAL_INTENT terminal=5 ordinary=1 rejected_reset=1 exception_reset=1");
    if (argc == 3) {
        HMODULE module;
        int (__cdecl *run)(void *);
        ntvdm_exe_session_initialize(&instance, 2u);
        if (!ntvdm_exe_session_activate(&instance) || !ntvdm_exe_session_thread_bind(&instance)) return 92;
        module = LoadLibraryA(argv[2]);
        if (!module) return 93;
        run = (int (__cdecl *)(void *))GetProcAddress(module, "thread_module_run");
        if (!run || run(&instance) || session_thread_current() != &instance) return 94;
        if (!FreeLibrary(module) || !session_thread_unbind(&instance) ||
                !ntvdm_exe_session_dispose_with_reason(&instance,NULL,NULL)) return 95;
        puts("THREAD_MODULE actual_redirector_entry=1 shared_binding=1 same_owner=1");
    }
    return 0;
}
