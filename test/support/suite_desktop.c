// Keep the entire integration tree off the interactive desktop, including
// helpers that allocate new consoles. Keep the desktop alive until exit.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include "desktop.h"

static HANDLE job;
static BOOL escaped, negative;

// Count only this job's starts. Never hold a process open across its exit
// or delay the desktop's window-event pump to wait for a notification.
static DWORD WINAPI count_images(void *port)
{
    static const WCHAR *const names[] = {
        L"conhost.exe", L"console-startup-observer.exe", L"suite-desktop.exe",
        L"node.exe", L"cmd.exe", L"cmake.exe", L"run16.exe", L"ntsrv.exe",
        L"ntcon.exe", L"ntvdm.exe", L"ntvwm.exe"
    };
    DWORD counts[ARRAYSIZE(names)] = {0}, other = 0, seen = 0, message;
    struct { DWORD tick, id; WCHAR image[64]; } recent[32];
    ULONG_PTR key;
    OVERLAPPED *pid;
    while (GetQueuedCompletionStatus(port, &message, &key, &pid, INFINITE) && key) {
        if (message != JOB_OBJECT_MSG_NEW_PROCESS) continue;
        HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)(ULONG_PTR)pid);
        if (!process) continue;
        WCHAR path[MAX_PATH];
        DWORD length = ARRAYSIZE(path);
        BOOL ours = FALSE;
        if (IsProcessInJob(process, job, &ours) && ours &&
            QueryFullProcessImageNameW(process, 0, path, &length)) {
            const WCHAR *name = wcsrchr(path, L'\\');
            DWORD i = 0;
            while (i < ARRAYSIZE(names) && _wcsicmp(names[i], name ? name + 1 : path)) ++i;
            if (i == ARRAYSIZE(names)) ++other;
            else ++counts[i];
            // Match worker starts to an isolated runtime and its observer interval.
            if (name && (!_wcsicmp(name, L"\\run16.exe") || !_wcsicmp(name, L"\\ntvdm.exe") ||
                         !_wcsicmp(name, L"\\ntsrv.exe") || !_wcsicmp(name, L"\\ntvwm.exe"))) {
                FILETIME start, end, kernel, user;
                if (GetProcessTimes(process, &start, &end, &kernel, &user)) {
                    ULARGE_INTEGER stamp;
                    stamp.LowPart = start.dwLowDateTime;
                    stamp.HighPart = start.dwHighDateTime;
                    printf("job-image %llu %lu %ls\n", stamp.QuadPart / 10000 - 11644473600000ULL,
                           (DWORD)(ULONG_PTR)pid, path);
                    fflush(stdout);
                }
            }
            DWORD at = seen % ARRAYSIZE(recent);
            recent[at].tick = GetTickCount();
            recent[at].id = (DWORD)(ULONG_PTR)pid;
            wcsncpy_s(recent[at].image, ARRAYSIZE(recent[at].image), name ? name + 1 : path, _TRUNCATE);
            ++seen;
        }
        CloseHandle(process);
    }
    if (escaped && !negative) {
        for (DWORD i = min(seen, ARRAYSIZE(recent)); i; --i) {
            DWORD at = (seen - i) % ARRAYSIZE(recent);
            fwprintf(stderr, L"job start tick=%lu pid=%lu image=%ls\n",
                     recent[at].tick, recent[at].id, recent[at].image);
        }
    }
    printf("{\"jobImages\":{\"identified\":%lu,\"other\":%lu", seen, other);
    for (DWORD i = 0; i < ARRAYSIZE(names); ++i) printf(",\"%ls\":%lu", names[i], counts[i]);
    puts("}}");
    return 0;
}

static BOOL object_is(HANDLE object, const WCHAR *name)
{
    WCHAR actual[128];
    DWORD bytes;
    return object && GetUserObjectInformationW(object, UOI_NAME, actual, sizeof(actual), &bytes)
        && !wcscmp(actual, name);
}

static BOOL isolated(void)
{
    WCHAR name[64];
    DWORD n = GetEnvironmentVariableW(L"NTVDM_SUITE_DESKTOP", name, ARRAYSIZE(name));
    HDESK desktop = GetThreadDesktop(GetCurrentThreadId());
    return n && n < ARRAYSIZE(name) && !wcsncmp(name, L"NTVDMSuite-", 11)
        && private_desktop(desktop) && object_is(desktop, name);
}

static void report_thread(DWORD id)
{
    WCHAR name[128] = L"?", path[MAX_PATH] = L"?";
    DWORD bytes, length = ARRAYSIZE(path);
    HDESK desktop = GetThreadDesktop(id);
    if (desktop) GetUserObjectInformationW(desktop, UOI_NAME, name, sizeof(name), &bytes);
    HANDLE thread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, id);
    DWORD pid = thread ? GetProcessIdOfThread(thread) : 0;
    if (thread) CloseHandle(thread);
    HANDLE process = pid ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) : NULL;
    BOOL member = FALSE;
    if (process) {
        if (IsProcessInJob(process, job, &member) && member)
            QueryFullProcessImageNameW(process, 0, path, &length);
        CloseHandle(process);
    }
    fwprintf(stderr, L"thread=%lu desktop=%ls pid=%lu member=%d image=%ls\n", id, name, pid, member, path);
}

// Observe only window-show events on the launcher's desktop. Never read text
// or interfere with another job. The private desktop is the isolation boundary.
static void CALLBACK shown(HWINEVENTHOOK hook, DWORD event, HWND window, LONG object,
                           LONG child, DWORD thread, DWORD when)
{
    DWORD pid, owner, query_error = 0;
    BOOL ours = FALSE;
    HANDLE process;
    WCHAR type[128] = L"?";
    (void)hook; (void)event;
    if (object != OBJID_WINDOW || child) return;
    owner = GetWindowThreadProcessId(window, &pid);
    if (!owner) return;
    process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return;
    IsProcessInJob(process, job, &ours);
    WCHAR image[MAX_PATH] = L"?";
    DWORD length = ARRAYSIZE(image);
    if (ours && !QueryFullProcessImageNameW(process, 0, image, &length)) query_error = GetLastError();
    CloseHandle(process);
    if (!ours || escaped) return;
    escaped = TRUE;
    if (!negative) {
        report_thread(owner);
        if (thread != owner) report_thread(thread);
    }
    GetClassNameW(window, type, ARRAYSIZE(type));
    if (!negative) fwprintf(stderr, L"Integration window escaped: time=%lu pid=%lu hwnd=%p class=%ls image=%ls eventThread=%lu ownerThread=%lu visible=%d queryError=%lu\n",
             when, pid, window, type, image, thread, owner, IsWindowVisible(window), query_error);
    TerminateJobObject(job, 125);
}

static DWORD supervise(HANDLE child)
{
    DWORD result = 125;
    for (;;) {
        MSG msg;
        DWORD state = MsgWaitForMultipleObjects(1, &child, FALSE, INFINITE, QS_ALLINPUT);
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        if (escaped || state == WAIT_FAILED) return 125;
        if (state == WAIT_OBJECT_0) {
            GetExitCodeProcess(child, &result);
            return result;
        }
    }
}

static int check_console(BOOL allocate)
{
    if (!isolated()) return 125;
    if (allocate) {
        FreeConsole();
        if (!AllocConsole()) return 125;
    }
    HWND window = GetConsoleWindow();
    DWORD thread = GetWindowThreadProcessId(window, NULL);
    return window && thread && GetThreadDesktop(thread) == GetThreadDesktop(GetCurrentThreadId()) ? 0 : 125;
}

// Exercise the failure path on a second isolated desktop. No input-desktop
// window may be created, even when this mode is invoked directly.
static int test_window(void)
{
    if (!isolated()) return 125;
    HWND window = CreateWindowW(L"STATIC", L"", WS_POPUP, 0, 0, 32, 32, NULL, NULL, NULL, NULL);
    if (!window) return 125;
    ShowWindow(window, SW_SHOWNOACTIVATE);
    Sleep(3000); // The supervisor must terminate this job before this point.
    return 1;
}

int wmain(int argc, wchar_t **argv)
{
    WCHAR name[64], station_name[128], target[196];
    DWORD bytes, status = 125;
    STARTUPINFOW start = { .cb = sizeof(start) };
    PROCESS_INFORMATION child;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {0};
    HDESK desktop = NULL;
    HWINEVENTHOOK hook;
    WCHAR *command;
    negative = argc == 3 && !wcscmp(argv[2], L"--test-window");

    if (argc == 2 && !wcscmp(argv[1], L"--verify")) return isolated() ? 0 : 125;
    if (argc == 2 && !wcscmp(argv[1], L"--check-console")) return check_console(TRUE);
    if (argc == 2 && (!wcscmp(argv[1], L"--check-dedicated") ||
                      !wcscmp(argv[1], L"--check-implicit"))) return check_console(FALSE);
    if (argc == 2 && !wcscmp(argv[1], L"--test-window")) return test_window();
    if (argc < 3 || (negative && !isolated())) return 125;
    // Preserve the Node command line, including quotes and empty arguments.
    command = GetCommandLineW();
    if (*command == L'"') {
        command = wcschr(command + 1, L'"');
        if (!command) return 125;
        ++command;
    } else command += wcscspn(command, L" \t");
    command += wcsspn(command, L" \t");
    swprintf_s(name, ARRAYSIZE(name), L"NTVDMSuite-%lu", GetCurrentProcessId());
    if (!GetUserObjectInformationW(GetProcessWindowStation(), UOI_NAME, station_name,
                                   sizeof(station_name), &bytes)) return 125;
    swprintf_s(target, ARRAYSIZE(target), L"%ls\\%ls", station_name, name);
    desktop = CreateDesktopW(name, NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!private_desktop(desktop)) return 125;
    hook = SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, NULL, shown, 0, 0,
                           WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    if (!hook) { fwprintf(stderr,L"Monitor error %lu\n",GetLastError()); return 125; }
    job = CreateJobObjectW(NULL, NULL);
    WCHAR trace[16] = {0};
    HANDLE reader = NULL;
    JOBOBJECT_ASSOCIATE_COMPLETION_PORT port = {0};
    if (job && wcscmp(argv[1], argv[0]) &&
        GetEnvironmentVariableW(L"NTVDM_TRACE_ENTRY", trace, ARRAYSIZE(trace)) == 6 &&
        !wcscmp(trace, L"images")) {
        port.CompletionKey = job;
        port.CompletionPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 1);
        if (port.CompletionPort && SetInformationJobObject(job, JobObjectAssociateCompletionPortInformation,
                &port, sizeof(port)))
            reader = CreateThread(NULL, 0, count_images, port.CompletionPort, 0, NULL);
    }
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (negative) {
        if (!GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME,
                                       name, sizeof(name), &bytes)) return 125;
        swprintf_s(target, ARRAYSIZE(target), L"%ls\\%ls", station_name, name);
    }
    start.lpDesktop = target;
    start.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    start.wShowWindow = SW_HIDE;
    start.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    start.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    start.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    DWORD creation = CREATE_NO_WINDOW;
    if (argc == 3 && !wcscmp(argv[2], L"--check-dedicated")) creation = CREATE_NEW_CONSOLE;
    if (argc == 3 && !wcscmp(argv[2], L"--check-implicit")) {
        if (!FreeConsole() && GetLastError() != ERROR_INVALID_HANDLE) return 125;
        creation = 0;
    }
    if (job && SetInformationJobObject(job, JobObjectExtendedLimitInformation,
            &limits, sizeof(limits)) && SetEnvironmentVariableW(L"NTVDM_SUITE_DESKTOP", name) &&
        CreateProcessW(argv[1], command, NULL, NULL, TRUE, CREATE_SUSPENDED | creation,
                       NULL, NULL, &start, &child)) {
        if (AssignProcessToJobObject(job, child.hProcess) && ResumeThread(child.hThread) != (DWORD)-1) {
            status = supervise(child.hProcess);
            if (GetEnvironmentVariableW(L"NTVDM_TRACE_ENTRY", NULL, 0) && argv[1] && wcscmp(argv[1], argv[0])) {
                JOBOBJECT_BASIC_ACCOUNTING_INFORMATION totals;
                if (QueryInformationJobObject(job, JobObjectBasicAccountingInformation, &totals, sizeof(totals), NULL))
                    printf("{\"suiteJob\":{\"processes\":%lu,\"userMs\":%lld,\"kernelMs\":%lld}}\n",
                        totals.TotalProcesses, totals.TotalUserTime.QuadPart / 10000, totals.TotalKernelTime.QuadPart / 10000);
            }
        } else TerminateProcess(child.hProcess, 125);
        CloseHandle(child.hThread);
        CloseHandle(child.hProcess);
    }
    if (negative) status = escaped ? 0 : 125;
    if (reader) {
        if (!PostQueuedCompletionStatus(port.CompletionPort, 0, 0, NULL)) {
            CloseHandle(port.CompletionPort);
            port.CompletionPort = NULL;
        }
        WaitForSingleObject(reader, INFINITE);
        CloseHandle(reader);
    }
    if (port.CompletionPort) CloseHandle(port.CompletionPort);
    if (job) CloseHandle(job);
    UnhookWinEvent(hook);
    CloseDesktop(desktop);
    return (int)status;
}
