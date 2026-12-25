#include "mvdm_vm_execute.h"
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

static HANDLE ntvdm_exe_test_invalidated, ntvdm_exe_test_gate, ntvdm_exe_test_observed;
static unsigned ntvdm_exe_test_checks, ntvdm_exe_test_starts, ntvdm_exe_test_mode;
#define NTVDM_EXE_TEST_CHECK(x) do { ++ntvdm_exe_test_checks; if (!(x)) { fprintf(stderr, "FAIL %u: %s (%lu)\n", __LINE__, #x, GetLastError()); ExitProcess(1); } } while (0)
HANDLE compat_vm_continuation_invalidated(compat_vm_continuation *request)
{ (void)request; return ntvdm_exe_test_invalidated; }
DWORD ntvdm_exe_vm_host_launch_context(ntvdm_exe_vm_host *host,
    const common_protocol_frontend_location *location, HANDLE *frontend, HANDLE *execution)
{
    (void)host; (void)location;
    if (ntvdm_exe_test_mode == 1) return ERROR_ACCESS_DENIED;
    *frontend = CreateEventW(NULL, TRUE, FALSE, NULL);
    *execution = CreateEventW(NULL, TRUE, FALSE, NULL);
    NTVDM_EXE_TEST_CHECK(*frontend && *execution);
    if (ntvdm_exe_test_mode == 2) NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_invalidated));
    return ERROR_SUCCESS;
}
DWORD ntvdm_exe_command_launch_start(compat_command_launch *launch, HANDLE frontend,
    HANDLE execution, DWORD flags, PROCESS_INFORMATION *child)
{
    WCHAR path[MAX_PATH], command[MAX_PATH + 80];
    STARTUPINFOW startup = {0};
    (void)launch;
    ++ntvdm_exe_test_starts;
    NTVDM_EXE_TEST_CHECK(!flags && frontend && execution);
    if (ntvdm_exe_test_mode == 3) return ERROR_FILE_NOT_FOUND;
    NTVDM_EXE_TEST_CHECK(GetModuleFileNameW(NULL, path, MAX_PATH));
    NTVDM_EXE_TEST_CHECK(swprintf_s(command, _countof(command), L"\"%s\" --child %llu", path,
        (unsigned long long)(ULONG_PTR)ntvdm_exe_test_gate) > 0);
    startup.cb = sizeof(startup);
    NTVDM_EXE_TEST_CHECK(CreateProcessW(path, command, NULL, NULL, TRUE, CREATE_NO_WINDOW,
        NULL, NULL, &startup, child));
    NTVDM_EXE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(), child->hProcess, GetCurrentProcess(),
        &ntvdm_exe_test_observed, SYNCHRONIZE, FALSE, 0));
    if (ntvdm_exe_test_mode >= 4) NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_invalidated));
    else NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_gate));
    return ERROR_SUCCESS;
}
int wmain(int argc, WCHAR **argv)
{
    SECURITY_ATTRIBUTES inherit = {sizeof(inherit), NULL, TRUE};
    common_protocol_frontend_location location = {0};
    DWORD code, error;
    const BOOL real_child = argc == 2 && !wcscmp(argv[1], L"--real-child");
    if (argc == 3 && !wcscmp(argv[1], L"--child")) {
        HANDLE wait = (HANDLE)(ULONG_PTR)_wcstoui64(argv[2], NULL, 10);
        return WaitForSingleObject(wait, 10000) == WAIT_OBJECT_0 ? 259 : 1;
    }
    if (argc != 1 && !real_child) return 2;
    ntvdm_exe_test_invalidated = CreateEventW(NULL, TRUE, FALSE, NULL);
    ntvdm_exe_test_gate = CreateEventW(&inherit, TRUE, FALSE, NULL);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_invalidated && ntvdm_exe_test_gate);
    for (ntvdm_exe_test_mode = 0; ntvdm_exe_test_mode < 6; ++ntvdm_exe_test_mode) {
        const BOOL starts_child = ntvdm_exe_test_mode == 0 || ntvdm_exe_test_mode == 4;
        if (starts_child != real_child) continue;
        ntvdm_exe_test_starts = 0; ntvdm_exe_test_observed = NULL;
        NTVDM_EXE_TEST_CHECK(ResetEvent(ntvdm_exe_test_invalidated) && ResetEvent(ntvdm_exe_test_gate));
        if (ntvdm_exe_test_mode == 5) NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_invalidated));
        code = 123;
        error = ntvdm_exe_mvdm_vm_command_execute((compat_vm_continuation *)1,
            (compat_command_launch *)1, (ntvdm_exe_vm_host *)1, &location, &code);
        NTVDM_EXE_TEST_CHECK(error == (DWORD)(ntvdm_exe_test_mode == 0 ? ERROR_SUCCESS : ntvdm_exe_test_mode == 1 ?
            ERROR_ACCESS_DENIED : ntvdm_exe_test_mode == 3 ? ERROR_FILE_NOT_FOUND : ERROR_OPERATION_ABORTED));
        NTVDM_EXE_TEST_CHECK(code == (ntvdm_exe_test_mode == 0 ? 259u : 0u));
        NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_starts == (ntvdm_exe_test_mode == 1 || ntvdm_exe_test_mode == 2 || ntvdm_exe_test_mode == 5 ? 0u : 1u));
        if (ntvdm_exe_test_mode == 4) NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_gate)); /* Owner releases the cancelled child. */
        if (ntvdm_exe_test_observed) {
            NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_observed, 10000) == WAIT_OBJECT_0);
            CloseHandle(ntvdm_exe_test_observed);
        }
    }
    CloseHandle(ntvdm_exe_test_gate); CloseHandle(ntvdm_exe_test_invalidated);
    printf("PASS %u command execution assertions (%s)\n", ntvdm_exe_test_checks,
        real_child ? "real child waits" : "pre-launch and launch failures");
    return 0;
}
