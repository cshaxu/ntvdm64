/* Immutable SOL Options boundary probe.  The command ID is discovered from
 * SOL's own menu; the test does not encode guest resources or synthesize a
 * replacement dialog. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "observer-desktop.h"
#include "../../../src/addon/test/host/window_signature.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static DWORD owner_pid;
static HWND game_window;
static HWND option_dialog;

static BOOL CALLBACK find_game(HWND window, LPARAM unused)
{
    WCHAR name[64];
    DWORD pid = 0;
    (void)unused;
    GetWindowThreadProcessId(window, &pid);
    if (pid == owner_pid && IsWindowVisible(window) &&
        GetClassNameW(window, name, ARRAYSIZE(name)) &&
        !wcscmp(name, L"Solitaire")) {
        owner_pid = pid;
        game_window = window;
    }
    return TRUE;
}

static BOOL CALLBACK find_options(HWND window, LPARAM unused)
{
    WCHAR name[64], title[128];
    DWORD pid = 0;
    (void)unused;
    GetWindowThreadProcessId(window, &pid);
    if (pid != owner_pid || !IsWindowVisible(window) ||
        !GetClassNameW(window, name, ARRAYSIZE(name)) ||
        wcscmp(name, L"#32770") ||
        !GetWindowTextW(window, title, ARRAYSIZE(title))) {
        return TRUE;
    }
    if (wcsstr(title, L"Options") != NULL) option_dialog = window;
    return TRUE;
}

static UINT options_command(HWND window)
{
    HMENU top = GetMenu(window);
    int outer;
    if (!top) return 0;
    for (outer = 0; outer < GetMenuItemCount(top); ++outer) {
        WCHAR caption[128] = L"", plain[128] = L"";
        unsigned source, target = 0;
        HMENU popup = GetSubMenu(top, (int)outer);
        GetMenuStringW(top, outer, caption, ARRAYSIZE(caption), MF_BYPOSITION);
        for (source = 0; caption[source] && target + 1 < ARRAYSIZE(plain); ++source)
            if (caption[source] != L'&') plain[target++] = caption[source];
        if (_wcsicmp(plain, L"Game")) continue;
        int item;
        if (!popup) continue;
        for (item = 0; item < GetMenuItemCount(popup); ++item) {
            WCHAR text[128] = L"";
            MENUITEMINFOW info = { sizeof(info), MIIM_STRING | MIIM_ID };
            info.dwTypeData = text;
            info.cch = ARRAYSIZE(text) - 1;
            if (!GetMenuItemInfoW(popup, item, TRUE, &info)) continue;
            if (wcsstr(text, L"Options") != NULL) return info.wID;
        }
    }
    return 0;
}

static BOOL worker_cpu_time(HANDLE process, ULONGLONG *milliseconds)
{
    FILETIME created, exited, kernel, user;
    ULARGE_INTEGER k, u;
    if (!GetProcessTimes(process, &created, &exited, &kernel, &user)) return FALSE;
    k.LowPart = kernel.dwLowDateTime; k.HighPart = kernel.dwHighDateTime;
    u.LowPart = user.dwLowDateTime; u.HighPart = user.dwHighDateTime;
    *milliseconds = (k.QuadPart + u.QuadPart) / 10000u;
    return TRUE;
}

static BOOL game_thread_cpu_time(DWORD thread_id, ULONGLONG *milliseconds)
{
    HANDLE thread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, thread_id);
    FILETIME created, exited, kernel, user;
    ULARGE_INTEGER k, u;
    BOOL ok;
    if (!thread) return FALSE;
    ok = GetThreadTimes(thread, &created, &exited, &kernel, &user);
    CloseHandle(thread);
    if (!ok) return FALSE;
    k.LowPart = kernel.dwLowDateTime; k.HighPart = kernel.dwHighDateTime;
    u.LowPart = user.dwLowDateTime; u.HighPart = user.dwHighDateTime;
    *milliseconds = (k.QuadPart + u.QuadPart) / 10000;
    return TRUE;
}

static BOOL toggle_setting(HWND dialog)
{
    HWND child;
    for (child = GetWindow(dialog, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        WCHAR name[32];
        DWORD_PTR before, after, reply;
        if (!IsWindowVisible(child) || !IsWindowEnabled(child) ||
            !GetClassNameW(child, name, ARRAYSIZE(name)) || _wcsicmp(name, L"Button") ||
            (GetWindowLongW(child, GWL_STYLE) & BS_TYPEMASK) != BS_AUTOCHECKBOX) continue;
        return SendMessageTimeoutW(child, BM_GETCHECK, 0, 0, SMTO_ABORTIFHUNG, 2000, &before) &&
               SendMessageTimeoutW(child, BM_CLICK, 0, 0, SMTO_ABORTIFHUNG, 2000, &reply) &&
               SendMessageTimeoutW(child, BM_GETCHECK, 0, 0, SMTO_ABORTIFHUNG, 2000, &after) &&
               after != before;
    }
    return FALSE;
}

int probe_active_sol(DWORD pid, HDESK desktop)
{
    HANDLE process;
    DWORD_PTR reply = 0;
    UINT command;
    ULONGLONG deadline, started, shown, cpu_before = 0, cpu_shown = 0, cpu_done = 0;
    BOOL cpu_before_ok, cpu_shown_ok;
    ULONGLONG thread_before = 0, thread_shown = 0, thread_done = 0;
    BOOL thread_before_ok, thread_shown_ok;
    DWORD game_thread;
    DWORD wait_ms = 10000;
    char wait_text[16];
    DWORD wait_chars = GetEnvironmentVariableA("MVDM_WOW_SOL_DIALOG_WAIT_MS", wait_text, sizeof(wait_text));
    if (wait_chars && wait_chars < sizeof(wait_text)) {
        unsigned long selected = strtoul(wait_text, NULL, 10);
        if (selected >= 10000 && selected <= 120000) wait_ms = selected;
    }
    owner_pid = pid;
    process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION,
                          FALSE, owner_pid);
    if (!process || !desktop) return 3;
    if (!game_window ||
        !SendMessageTimeoutW(game_window, WM_NULL, 0, 0, SMTO_ABORTIFHUNG,
                             wait_ms == 10000 ? 2000 : wait_ms, &reply)) {
        printf("SOL options: no responsive game window\n");
        return 4;
    }
    game_thread = GetWindowThreadProcessId(game_window, NULL);
    printf("SOL options: game-thread=%lu\n", game_thread);
    command = options_command(game_window);
    if (!command) {
        printf("SOL options: no Options command in guest menu\n");
        return 5;
    }
    printf("SOL options: command=%u\n", command);
    cpu_before_ok = worker_cpu_time(process, &cpu_before);
    thread_before_ok = game_thread_cpu_time(game_thread, &thread_before);
    started = GetTickCount64();
    if (!PostMessageW(game_window, WM_COMMAND, command, 0)) return 6;
    deadline = GetTickCount64() + wait_ms;
    do {
        option_dialog = NULL;
        EnumDesktopWindows(desktop, find_options, 0);
        if (option_dialog) break;
        if (WaitForSingleObject(process, 0) != WAIT_TIMEOUT) {
            DWORD worker_exit = STILL_ACTIVE;
            BOOL known = GetExitCodeProcess(process, &worker_exit);
            printf("SOL options: worker exited before modal dialog "
                "exit_known=%u exit=%08lX elapsed_ms=%llu\n",
                known, worker_exit,
                (unsigned long long)(GetTickCount64() - started));
            return 7;
        }
        Sleep(25);
    } while (GetTickCount64() < deadline);
    if (!option_dialog) {
        printf("SOL options: modal dialog did not appear\n");
        return 8;
    }
    if (GetWindow(option_dialog, GW_OWNER) != game_window ||
        !GetDlgItem(option_dialog, IDOK) || !GetDlgItem(option_dialog, IDCANCEL) ||
        IsWindowEnabled(game_window)) {
        printf("SOL options: incorrect owner, settings buttons or modal state\n");
        return 8;
    }
    printf("SOL options: Game > Options visible; owner and OK/Cancel controls verified\n");
    shown = GetTickCount64();
    cpu_shown_ok = worker_cpu_time(process, &cpu_shown);
    thread_shown_ok = game_thread_cpu_time(game_thread, &thread_shown);
    printf("SOL options: dialog-visible-ms=%llu\n", (unsigned long long)(shown - started));
    if (!toggle_setting(option_dialog)) { puts("Options setting did not change"); return 9; }
    if (!PostMessageW(option_dialog, WM_CLOSE, 0, 0)) {
        printf("SOL options: dialog close post failed error=%lu\n", GetLastError());
        return 9;
    }
    deadline = GetTickCount64() + wait_ms;
    do {
        option_dialog = NULL;
        EnumDesktopWindows(desktop, find_options, 0);
        if (!option_dialog) break;
        Sleep(25);
    } while (GetTickCount64() < deadline);
    {
        DWORD worker_wait = WAIT_TIMEOUT, parent_error = 0, worker_exit = STILL_ACTIVE;
        BOOL parent_responded = FALSE;
        if (!option_dialog) {
            worker_wait = WaitForSingleObject(process, 0);
            if (worker_wait == WAIT_TIMEOUT) {
                SetLastError(ERROR_SUCCESS);
                parent_responded = SendMessageTimeoutW(game_window, WM_NULL,
                    0, 0, SMTO_ABORTIFHUNG,
                    wait_ms == 10000 ? 2000 : wait_ms, &reply) != 0;
                parent_error = GetLastError();
            }
        }
        if (option_dialog || worker_wait != WAIT_TIMEOUT || !parent_responded) {
            (void)GetExitCodeProcess(process, &worker_exit);
            printf("SOL options: modal close or parent recovery failed "
                "dialog=%u worker_wait=%lu worker_exit=%08lX "
                "parent_responded=%u parent_error=%lu elapsed_ms=%llu\n",
                option_dialog != NULL, worker_wait, worker_exit,
                parent_responded, parent_error,
                (unsigned long long)(GetTickCount64() - shown));
            return 10;
        }
    }
    printf("SOL options: dialog-close-recovery-ms=%llu\n", (unsigned long long)(GetTickCount64() - shown));
    if (cpu_before_ok && cpu_shown_ok && worker_cpu_time(process, &cpu_done))
        printf("SOL options: worker-cpu-open-ms=%llu worker-cpu-close-ms=%llu\n",
            (unsigned long long)(cpu_shown - cpu_before),
            (unsigned long long)(cpu_done - cpu_shown));
    if (thread_before_ok && thread_shown_ok && game_thread_cpu_time(game_thread, &thread_done))
        printf("SOL options: game-thread-cpu-open-ms=%llu game-thread-cpu-close-ms=%llu\n",
            (unsigned long long)(thread_shown - thread_before),
            (unsigned long long)(thread_done - thread_shown));
    puts("PASS SOL Options command, modal dialog, close and parent recovery");
    CloseHandle(process);
    return 0;
}

int play_sol(DWORD worker, HDESK desktop, const char *prefix);

static int run_private_probe(const char *runtime, DWORD instance, DWORD worker, const char *prefix)
{
    char target[MAX_PATH];
    char run16[MAX_PATH], sol[MAX_PATH], command[2 * MAX_PATH + 64];
    STARTUPINFOA startup = { sizeof(startup) };
    PROCESS_INFORMATION launcher = {0};
    HDESK desktop = GetThreadDesktop(GetCurrentThreadId());
    ULONGLONG deadline;
    DWORD code = ERROR_PROCESS_ABORTED;
    int result;
    if (!desktop || !GetFullPathNameA(runtime, MAX_PATH, run16, NULL) ||
            strlen(run16) + sizeof("\\system32\\run16.exe") > sizeof(run16))
        return 21;
    strcat_s(run16, sizeof(run16), "\\system32\\run16.exe");
    if (strlen(runtime) + sizeof("\\SOL.EXE") > sizeof(sol)) return 21;
    strcpy_s(sol, sizeof(sol), runtime); strcat_s(sol, sizeof(sol), "\\SOL.EXE");
    sprintf_s(command, sizeof(command), "\"%s\" --id=%lu --wait \"%s\"", run16, instance, sol);
    /* SW_SHOWNORMAL is for the WOW application window only. */
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_SHOWNORMAL;
    if (!observer_desktop_path(desktop, target)) return 21;
    startup.lpDesktop = target;
    if (!CreateProcessA(run16, command, NULL, NULL, FALSE, CREATE_NO_WINDOW,
            NULL, runtime, &startup, &launcher)) {
        printf("SOL options: launch failed error=%lu\n", GetLastError());
        return 21;
    }
    CloseHandle(launcher.hThread);
    deadline = GetTickCount64() + 60000;
    owner_pid = worker; game_window = NULL;
    do {
        EnumDesktopWindows(desktop, find_game, 0);
        if (game_window) break;
        if (WaitForSingleObject(launcher.hProcess, 0) != WAIT_TIMEOUT) break;
        Sleep(25);
    } while (GetTickCount64() < deadline);
    if (!game_window || !owner_pid || owner_pid != worker) {
        GetExitCodeProcess(launcher.hProcess, &code);
        printf("SOL options: no owned Solitaire window launcher=%lu\n", code);
        result = 22;
    } else {
        WCHAR name[64], caption[128];
        if (!GetClassNameW(game_window, name, ARRAYSIZE(name)) ||
            !GetWindowTextW(game_window, caption, ARRAYSIZE(caption)) ||
            wcscmp(caption, L"Solitaire")) result = 23;
        else {
            window_signature(game_window, name, caption);
            printf("Solitaire ready pid=%lu hwnd=%p\n", owner_pid, game_window);
            result = play_sol(owner_pid, desktop, prefix);
        }
    }
    if (result) { CloseHandle(launcher.hProcess); return result; }
    if (WaitForSingleObject(launcher.hProcess, 65000) != WAIT_OBJECT_0) {
        printf("SOL options: launcher did not finish after owned close\n");
        TerminateProcess(launcher.hProcess, ERROR_PROCESS_ABORTED);
        WaitForSingleObject(launcher.hProcess, 5000);
        result = result ? result : 24;
    } else if (!result && (!GetExitCodeProcess(launcher.hProcess, &code) || code)) {
        printf("SOL options: launcher exit=%lu\n", code);
        result = 24;
    }
    CloseHandle(launcher.hProcess);
    return result;
}

int main(int argc, char **argv)
{
    if (argc == 7 && !strcmp(argv[1], "session")) {
        DWORD worker = strtoul(argv[3], NULL, 10);
        if (!worker || strncmp(argv[4], "NTVDMConsoleTest-", 17)) return 2;
        HDESK desk = OpenDesktopA(argv[4], 0, FALSE, DESKTOP_READOBJECTS | DESKTOP_WRITEOBJECTS | DESKTOP_ENUMERATE);
        if (!desk || !SetThreadDesktop(desk)) return 3;
        return run_private_probe(argv[2], strtoul(argv[6],NULL,10), worker, argv[5]);
    }
    return 2;
}
