#include <stdint.h>
#include <windows.h>

#include "compat/runtime/thread_lifecycle_interface.h"
#include "compat/wow/wow_user_session_binding_interface.h"
#include "ntvdm-exe/session/session.h"
#include "ntvdm-exe/softpc/mvdm_softpc_guest_memory.h"

extern void *setup_global_data_ptr(void);
extern void setup_vga_globals(void);
extern void sas_init(uint32_t size);
extern void sas_term(void);
extern void c_cpu_init(void);
extern void c_cpu_simulate(void);
extern void c_setIP(uint16_t value);
extern unsigned char *c_GetPhyAdd(uint32_t address);
extern HANDLE WINAPI host_CreateThread(LPSECURITY_ATTRIBUTES attributes,
    DWORD stack_size, LPTHREAD_START_ROUTINE start, LPVOID parameter,
    DWORD flags, LPDWORD thread_id);
extern VOID WINAPI host_ExitThread(DWORD exit_code);

static void report(const char *text)
{
    DWORD written;

    (void)WriteFile(GetStdHandle(STD_ERROR_HANDLE), text,
        (DWORD)lstrlenA(text), &written, NULL);
}

typedef struct worker_exit_request {
    DWORD exit_code;
} worker_exit_request;

static DWORD WINAPI run_guest_and_exit(LPVOID parameter)
{
    const worker_exit_request *request = (const worker_exit_request *)parameter;

    /* This is the original direct CCPU unsimulate BOP.  It causes the
     * simulator to return through the TLS frame created for this host thread.
     * It is not a product BOP handler replacement. */
    c_setIP(UINT16_C(0xfff0));
    c_cpu_simulate();
    host_ExitThread(request->exit_code);
    return 1u;
}

typedef struct native_return_request {
    ntvdm_exe_session *owner;
    compat_wow_user_runtime *runtime;
    DWORD value;
    LONG calls;
} native_return_request;

static DWORD WINAPI run_native_and_return(LPVOID parameter)
{
    native_return_request *request = parameter;
    compat_wow_user_runtime_thread *binding = wow_user_runtime_current();

    InterlockedIncrement(&request->calls);
    if (session_thread_current() != request->owner || !binding ||
        binding->runtime != request->runtime ||
        !wow_user_runtime_enter(binding) || !wow_user_runtime_leave(binding)) return 0u;
    return request->value;
}

int main(void)
{
    ntvdm_exe_session owner;
    HANDLE thread;
    DWORD exit_code, thread_id = 0;
    compat_wow_user_runtime runtime = COMPAT_WOW_USER_RUNTIME_INITIALIZER;
    compat_wow_user_session_binding registration = {0};
    native_return_request request = { &owner, &runtime, 0x4a21u, 0 };
    worker_exit_request abnormal = { 53u };
    worker_exit_request normal = { 0u };
    static const unsigned char guest_exit[] = { 0xd6, 0xfe };

    ntvdm_exe_session_initialize(&owner, 420u);
    if (!compat_runtime_thread_initialize() || !ntvdm_exe_session_activate(&owner) ||
        !ntvdm_exe_session_thread_bind(&owner) ||
        setup_global_data_ptr() == NULL)
        return 1;
    sas_init(UINT32_C(0x00200000));
    if (!ntvdm_exe_session_guest_memory_begin(&owner)) {
        sas_term();
        return 2;
    }
    setup_vga_globals();
    c_cpu_init();
    CopyMemory(c_GetPhyAdd(UINT32_C(0x000ffff0)), guest_exit,
        sizeof(guest_exit));

    /* A nonzero worker end must run the original host_ExitThread cleanup
     * before the next worker obtains its own CCPU TLS/jmp frame. */
    thread = host_CreateThread(NULL, 0u, run_guest_and_exit, &abnormal, 0u, NULL);
    if (thread == NULL) return 3;
    if (WaitForSingleObject(thread, 5000u) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(thread, &exit_code)) {
        CloseHandle(thread);
        return 4;
    }
    CloseHandle(thread);
    if (exit_code != abnormal.exit_code) return 5;

    thread = host_CreateThread(NULL, 0u, run_guest_and_exit, &normal, 0u, NULL);
    if (thread == NULL) return 6;
    if (WaitForSingleObject(thread, 5000u) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(thread, &exit_code)) {
        CloseHandle(thread);
        return 7;
    }
    CloseHandle(thread);
    if (exit_code != normal.exit_code ||
        !compat_wow_user_session_attach(&registration, &owner.host_context, &runtime)) return 9;
    thread = host_CreateThread(NULL, 0u, run_native_and_return, &request, 0u, &thread_id);
    if (!thread) return 10;
    if (!thread_id || WaitForSingleObject(thread, 5000u) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(thread, &exit_code)) {
        CloseHandle(thread);
        return 11;
    }
    CloseHandle(thread);
    if (exit_code != request.value || request.calls != 1 ||
        !compat_wow_user_session_detach(&registration)) return 12;
    report("CCPU host WINAPI natural return and WOW owner OK\n");
    ntvdm_exe_session_guest_memory_end(&owner);
    if (!session_thread_unbind(&owner) || !ntvdm_exe_session_dispose_with_reason(&owner,NULL,NULL)) {
        sas_term();
        return 8;
    }
    sas_term();
    report("CCPU thread lifecycle normal-and-abnormal OK\n");
    return 0;
}
