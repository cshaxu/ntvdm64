// Keep the entire integration tree off the interactive desktop, including
// helpers that allocate new consoles. Keep the desktop alive until exit.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "desktop.h"

static HANDLE job;
static WCHAR visible_setup[64];
static BOOL escaped, negative;

// Count only this job's starts. Never hold a process open across its exit
// or delay the desktop's window-event pump to wait for a notification.
static DWORD WINAPI count_images(void *port)
{
    static const WCHAR *const names[] = {
        L"conhost.exe", L"console-startup-observer.exe", L"suite-desktop.exe",
        L"node.exe", L"cmd.exe", L"cmake.exe", L"run16.exe", L"ntsrv.exe",
        L"ntcon.exe", L"ntvdm.exe", L"ntvwm.exe",
        L"ctest-batch.exe", L"basesrv-service-reservation-test.exe",
        L"worker-wait-test.exe", L"worker-lifecycle-test.exe",
        L"addon-cli-driver.exe"
    };
    DWORD counts[ARRAYSIZE(names)] = {0}, other = 0, seen = 0, message;
    // Emit only after the supervised writers have closed their streams. A
    // line printed while a child writes a large JSON receipt can split it.
    struct image_count { struct image_count *next; DWORD count; WCHAR file[MAX_PATH]; };
    struct image_count *others = NULL;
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
            if (i == ARRAYSIZE(names)) {
                ++other;
                const WCHAR *file = name ? name + 1 : path;
                struct image_count *entry = others;
                while (entry && _wcsicmp(entry->file, file)) entry = entry->next;
                if (!entry) {
                    entry = calloc(1, sizeof(*entry));
                    if (entry) {
                        wcscpy_s(entry->file, MAX_PATH, file);
                        entry->next = others;
                        others = entry;
                    }
                }
                if (entry) ++entry->count;
            }
            else ++counts[i];
            // Match worker starts to an isolated runtime and its observer interval.
            if (name && (!_wcsicmp(name, L"\\run16.exe") || !_wcsicmp(name, L"\\ntvdm.exe") ||
                         !_wcsicmp(name, L"\\ntsrv.exe") || !_wcsicmp(name, L"\\ntvwm.exe") ||
                         !_wcsicmp(name, L"\\edit.exe"))) {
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
    while (others) {
        struct image_count *entry = others;
        others = entry->next;
        printf("job-other %lu %ls\n", entry->count, entry->file);
        free(entry);
    }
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
    GetClassNameW(window, type, ARRAYSIZE(type));
    if (ours && *visible_setup && (!wcscmp(type,L"LibKvmWindow") || !wcscmp(type,L"#32770"))) {
        HANDLE setup = OpenJobObjectW(JOB_OBJECT_QUERY, FALSE, visible_setup);
        BOOL member = FALSE;
        if (setup) {
            IsProcessInJob(process, setup, &member);
            CloseHandle(setup);
        }
        if (member) { CloseHandle(process); return; }
    }
    CloseHandle(process);
    if (!ours || escaped) return;
    escaped = TRUE;
    if (!negative) {
        report_thread(owner);
        if (thread != owner) report_thread(thread);
    }
    if (!negative) fwprintf(stderr, L"Integration window escaped: time=%lu pid=%lu hwnd=%p class=%ls image=%ls eventThread=%lu ownerThread=%lu visible=%d queryError=%lu\n",
             when, pid, window, type, image, thread, owner, IsWindowVisible(window), query_error);
    TerminateJobObject(job, 125);
}

// The supervisor is already alive before the first writer. Watch its
// managed output tree without another process, a directory scan or a timer.
typedef struct {
    HANDLE root;
    OVERLAPPED op;
    DWORD side;
    BOOL delivery, bad, probe, evidence;
    WCHAR *prefix;
    LARGE_INTEGER ticks;
    BYTE buffer[2][512 * 1024];
} WRITE_GUARD;
static WRITE_GUARD guard;

static BOOL arm(void)
{
    ResetEvent(guard.op.hEvent);
    return ReadDirectoryChangesExW(guard.root, guard.buffer[guard.side], sizeof guard.buffer[0],
        TRUE, FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_SIZE,
        NULL, &guard.op, NULL, ReadDirectoryNotifyExtendedInformation);
}

static BOOL begin_guard(WCHAR *dir, WCHAR *prefix)
{
    guard.prefix = prefix;
    guard.delivery = GetEnvironmentVariableW(L"NTVDM_DELIVERY_TEST_ROOT", NULL, 0) != 0;
    guard.root = CreateFileW(dir, FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    guard.op.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    return guard.root != INVALID_HANDLE_VALUE && guard.op.hEvent && arm();
}

static BOOL begins(const WCHAR *path, const WCHAR *prefix)
{
    return !_wcsnicmp(path, prefix, wcslen(prefix));
}

static BOOL ends(const WCHAR *path, const WCHAR *suffix)
{
    size_t size = wcslen(path), tail = wcslen(suffix);
    return size >= tail && !_wcsicmp(path + (size - tail), suffix);
}

// Match only framework reports, not the contents of guest disks or setup media.
static BOOL retired_report(const WCHAR *path)
{
    const WCHAR *sep = wcschr(path, L'\\');
    if (!sep) return FALSE;
    const WCHAR *name = sep + 1;
    if (ends(name,L".console.txt") && (begins(path,L"disk-") || begins(path,L"setup-") || begins(path,L"win3"))) return TRUE;
    if (begins(path,L"dos-shell\\"))
        return ends(name,L".console.txt");
    if (begins(path,L"win16-"))
        return !wcschr(name,L'\\') && (ends(name,L".launch") || !_wcsicmp(name,L"menu.log") ||
            (ends(name,L".txt") && _wcsicmp(name,L"lifetime.txt") &&
             _wcsicmp(name,L"tones.txt") && _wcsicmp(name,L"MSGPEER-FAIL.txt")));
    BOOL editors = begins(path,L"win") && sep - path >= 5 && begins(path+5,L"-vdmboot-windowed-editors\\");
    if (!editors && !begins(path,L"win101-ntdos") && !begins(path,L"win203-ntdos") &&
        !begins(path,L"disk-") && !begins(path,L"setup-") && !begins(path,L"win3")) return FALSE;
    BOOL archive = editors && !begins(path,L"win3");
    if (archive && begins(name,L"failure\\")) {
        guard.evidence = TRUE;
        return FALSE;
    }
    if (archive && (begins(name,L"witness\\") || begins(name,L"lfn\\"))) return TRUE;
    BOOL runtime = begins(name,L"runtime\\");
    if (runtime) name += 8;
    if (wcschr(name,L'\\')) return FALSE;
    if (ends(name,L".txt.screen") || ends(name,L".frame.txt") || !_wcsicmp(name,L"basic.screen") ||
        !_wcsicmp(name,L"windowed-prompt.txt") || (begins(name,L"select-") && ends(name,L".txt")) ||
        (wcsstr(name,L".input-") && ends(name,L".txt"))) return TRUE;
    if (runtime && !_wcsicmp(name,L"observer.txt")) return TRUE;
    if (!archive) return FALSE;
    if (runtime) return ends(name,L".json") || !_wcsicmp(name,L"levels.log") ||
                        !_wcsicmp(name,L"levels.err") || !_wcsicmp(name,L"audio-ready.txt");
    return begins(name,L"controller-build.") || ends(name,L".bin") || ends(name,L".rdy") ||
           ends(name,L".end") || !_wcsicmp(name,L"bootlog.txt") || !_wcsicmp(name,L"boot.json") ||
           !_wcsicmp(name,L"input-timings.json") || !_wcsicmp(name,L"editor-result.json");
}

static BOOL allowed(WCHAR *path, BOOL directory)
{
    if (!*guard.prefix) return FALSE;
    size_t n = wcslen(guard.prefix);
    if (_wcsnicmp(path, guard.prefix, n)) return TRUE;
    path += n;
    if (!_wcsicmp(path,L"unit-tests")) return guard.delivery && directory;
    if (!_wcsnicmp(path,L"unit-tests\\",11))
        return guard.delivery && !directory && !_wcsicmp(path+11,L"checkpoint.json");
    if (directory) return TRUE;
    if (!wcschr(path,L'\\') && begins(path,L"failure-") && ends(path,L".txt")) {
        guard.evidence = TRUE;
        return TRUE;
    }
    if (!wcschr(path,L'\\'))
        return !_wcsicmp(path,L"timings.json") ||
               (guard.delivery && !_wcsicmp(path,L"completed-gates.json"));
    if (retired_report(path)) return FALSE;
    return _wcsnicmp(path,L"commands\\",9) && !wcsstr(path,L"\\starts.json") && !wcsstr(path,L".bmp.gz");
}

static BOOL consume_changes(BOOL done)
{
    DWORD bytes;
    if (done) CancelIoEx(guard.root, &guard.op);
    if (!GetOverlappedResult(guard.root, &guard.op, &bytes, TRUE))
        return done && GetLastError() == ERROR_OPERATION_ABORTED;
    BYTE *batch = guard.buffer[guard.side];
    guard.side ^= 1;
    if (!bytes || (!done && !arm())) return FALSE;
    for (DWORD offset = 0; offset < bytes;) {
        FILE_NOTIFY_EXTENDED_INFORMATION *entry = (void *)(batch + offset);
        if (!*guard.prefix || (entry->Action != FILE_ACTION_REMOVED && entry->Action != FILE_ACTION_RENAMED_OLD_NAME)) {
            WCHAR file[1024];
            if (entry->FileNameLength >= sizeof file) return FALSE;
            memcpy(file, entry->FileName, entry->FileNameLength);
            file[entry->FileNameLength / sizeof(WCHAR)] = 0;
            if (!guard.bad && !allowed(file, (entry->FileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)) {
                if (!guard.probe) fwprintf(stderr,L"Unexpected test write: %ls\n",file);
                guard.bad = TRUE;
            }
        }
        if (!entry->NextEntryOffset) break;
        offset += entry->NextEntryOffset;
    }
    return TRUE;
}

static BOOL prepare_guard(int argc, wchar_t **argv)
{
    if (!wcscmp(argv[1],argv[0])) return TRUE;
    for (int i = 2; i+1 < argc; i++) {
        BOOL units = !wcscmp(argv[i],L"--output-root");
        if (!units && wcscmp(argv[i],L"--log-root")) continue;
        WCHAR dir[MAX_PATH];
        DWORD size = GetFullPathNameW(argv[i+1], ARRAYSIZE(dir), dir, NULL);
        if (!size || size >= ARRAYSIZE(dir)) return FALSE;
        WCHAR *name = wcsrchr(dir,L'\\');
        if (!name) return FALSE;
        // A nested interactive group writes under Full. Guard the same
        // suite root as the parent without treating the group as L0.
        if (units && _wcsicmp(name+1, L"unit-tests")) {
            *name = 0;
            name = wcsrchr(dir,L'\\');
            units = FALSE;
        }
        if (!name || _wcsicmp(name+1, units ? L"unit-tests" : L"Full")) return FALSE;
        *name = 0;
        // Standalone L0 has no result directory. Watch the configured
        // scratch root, including short-lived creations outside the old tree.
        if (units && GetEnvironmentVariableW(L"NTVDM_DELIVERY_TEST_ROOT", NULL, 0)) {
            name = wcsrchr(dir,L'\\');
            if (!name || _wcsicmp(name+1,L"Full")) return FALSE;
            *name = 0;
            units = FALSE;
        } else if (units) {
            DWORD count = GetEnvironmentVariableW(L"NTVDM_TEMP",dir,ARRAYSIZE(dir));
            if (!count || count >= ARRAYSIZE(dir)) return FALSE;
        }
        LARGE_INTEGER start, end;
        QueryPerformanceCounter(&start);
        BOOL ok = begin_guard(dir,units ? L"" : L"Full\\");
        QueryPerformanceCounter(&end);
        guard.ticks.QuadPart = end.QuadPart - start.QuadPart;
        return ok;
    }
    return TRUE;
}

static DWORD supervise(HANDLE child)
{
    DWORD result = 125;
    HANDLE signals[] = {child,guard.op.hEvent};
    for (;;) {
        MSG msg;
        DWORD state = MsgWaitForMultipleObjects(guard.root ? 2 : 1, signals, FALSE, INFINITE, QS_ALLINPUT);
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        if (escaped || state == WAIT_FAILED) return 125;
        BOOL done = state == WAIT_OBJECT_0;
        if (guard.root && (done || state == WAIT_OBJECT_0 + 1)) {
            LARGE_INTEGER start, end;
            QueryPerformanceCounter(&start);
            BOOL ok = consume_changes(done);
            QueryPerformanceCounter(&end);
            guard.ticks.QuadPart += end.QuadPart - start.QuadPart;
            if (!ok) {
                fwprintf(stderr,L"Lost test write notifications (%lu)\n",GetLastError());
                return 125;
            }
        }
        if (done) {
            GetExitCodeProcess(child, &result);
            if (guard.root && GetEnvironmentVariableW(L"NTVDM_TRACE_ENTRY", NULL, 0)) {
                LARGE_INTEGER frequency;
                QueryPerformanceFrequency(&frequency);
                printf("write-guard-ms %.3f\n",1000.0 * (double)guard.ticks.QuadPart / (double)frequency.QuadPart);
            }
            return (guard.bad || guard.evidence) && !result ? 126 : result;
        }
    }
}

// Exercise transient writes in the existing console self-check only for
// L0. Test the same kernel registration and decision as the parent.
static BOOL verify_guard(void)
{
    if (!retired_report(L"win101-ntdos\\allow.input-1.txt") ||
        !retired_report(L"disk-622\\basic.screen") ||
        !retired_report(L"dos-shell\\console\\shell.txt.console.txt") ||
        !retired_report(L"win16-documents\\calc.launch") ||
        !retired_report(L"winme-vdmboot-windowed-editors\\runtime\\continuity.json") ||
        !retired_report(L"win95-vdmboot-windowed-editors\\witness\\A.BIN") ||
        !retired_report(L"dos-shell\\bridge\\gui.txt.console.txt") ||
        retired_report(L"win16-desktop\\lifetime.txt") ||
        retired_report(L"win203-ntdos-setup\\media\\select-1.txt") ||
        !retired_report(L"win98-vdmboot-windowed-editors\\runtime\\observer.txt")) return FALSE;
    if (retired_report(L"win95-vdmboot-windowed-editors\\failure\\witness\\A.BIN") ||
        !guard.evidence) return FALSE;
    guard.evidence = FALSE;
    WCHAR temp[MAX_PATH], dir[MAX_PATH], name[MAX_PATH], moved[MAX_PATH];
    DWORD length = GetTempPathW(MAX_PATH, temp);
    if (!length || length >= MAX_PATH ||
        swprintf_s(dir, MAX_PATH, L"%lsio-%lu", temp, GetCurrentProcessId()) < 0 ||
        !CreateDirectoryW(dir, NULL)) return FALSE;
    BOOL ok = FALSE;
    if (swprintf_s(name, MAX_PATH,L"%ls\\trace.log",dir) < 0 ||
        swprintf_s(moved, MAX_PATH,L"%ls\\moved",dir) < 0) goto cleanup;
    for (int test = 0; test < 3; ++test) {
        HANDLE h = CreateFileW(name, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
        if (h == INVALID_HANDLE_VALUE) goto cleanup;
        CloseHandle(h);
        if (!test && !DeleteFileW(name)) goto cleanup;
        guard.bad = FALSE;
        guard.probe = TRUE;
        if (!begin_guard(dir,L"")) goto cleanup;
        h = CreateFileW(name, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL);
        if (h == INVALID_HANDLE_VALUE) goto cleanup;
        DWORD bytes;
        BOOL changed = WriteFile(h,"x",1,&bytes,NULL) && bytes == 1 &&
            SetFilePointer(h,0,NULL,FILE_BEGIN) == 0 && SetEndOfFile(h);
        CloseHandle(h);
        if (!changed || (test == 2 && !MoveFileW(name,moved)) ||
            (!test && !DeleteFileW(name)) || !consume_changes(TRUE) || !guard.bad) goto cleanup;
        CloseHandle(guard.op.hEvent);
        CloseHandle(guard.root);
        if (test && !DeleteFileW(test == 2 ? moved : name)) goto cleanup;
    }
    guard.bad = FALSE;
    if (!begin_guard(dir,L"")) goto cleanup;
    ok = CreateDirectoryW(moved,NULL) && RemoveDirectoryW(moved) && consume_changes(TRUE) && guard.bad;
    CloseHandle(guard.op.hEvent);
    CloseHandle(guard.root);
cleanup:
    return RemoveDirectoryW(dir) && ok;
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
    if (argc == 2 && !wcscmp(argv[1], L"--check-files")) return !check_console(TRUE) && verify_guard() ? 0 : 125;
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
    if (!negative && GetEnvironmentVariableW(L"NTVDM_VISIBLE_SETUP",NULL,0))
        wcscpy_s(visible_setup, ARRAYSIZE(visible_setup), name);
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
        if (AssignProcessToJobObject(job, child.hProcess) && prepare_guard(argc,argv) && ResumeThread(child.hThread) != (DWORD)-1) {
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
