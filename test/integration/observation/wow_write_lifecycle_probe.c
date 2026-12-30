/* Drive both launches on the existing WOW desktop. Only the owned worker's
 * WRITE windows are eligible, including the native Save As owned popup. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <wchar.h>
#include "observer-desktop.h"
#include "../../../src/addon/test/host/window_signature.h"

typedef struct {
    DWORD pid;
    HWND main, document, page, save;
    BOOL cpu_error;
} write_ui;

static BOOL CALLBACK child(HWND w, LPARAM context)
{
    write_ui *ui = (write_ui *)context;
    WCHAR name[64];
    DWORD pid;
    if (GetWindowThreadProcessId(w, &pid) && pid == ui->pid &&
        IsWindowVisible(w) && GetClassNameW(w, name, ARRAYSIZE(name))) {
        if (!wcscmp(name, L"MSWRITE_DOC") && IsChild(ui->main, w)) ui->document = w;
        if (!wcscmp(name, L"MSWRITE_PAGEINFO") && IsChild(ui->main, w)) ui->page = w;
        if (!_wcsicmp(name, L"Static")) {
            WCHAR text[256];
            if (GetWindowTextW(w, text, ARRAYSIZE(text)) &&
                wcsstr(text, L"The NTVDM CPU has encountered an illegal instruction")) ui->cpu_error = TRUE;
        }
    }
    return TRUE;
}

static BOOL CALLBACK top(HWND w, LPARAM context)
{
    write_ui *ui = (write_ui *)context;
    WCHAR name[64], title[128];
    DWORD pid;
    GetWindowThreadProcessId(w, &pid);
    if (ui->pid != pid || !IsWindowVisible(w) ||
        !GetClassNameW(w, name, ARRAYSIZE(name))) return TRUE;
    if (!wcscmp(name, L"MSWRITE_MENU")) {
        ui->main = w;
        EnumChildWindows(w, child, context);
    } else if (!wcscmp(name, L"#32770")) {
        if (GetWindowTextW(w, title, ARRAYSIZE(title)) && !wcscmp(title, L"Save As"))
            ui->save = w;
        else EnumChildWindows(w, child, context);
    }
    return TRUE;
}

static BOOL CALLBACK diagnose(HWND w, LPARAM context)
{
    DWORD pid;
    DWORD thread = GetWindowThreadProcessId(w, &pid);
    WCHAR title[128] = {0}, name[64] = {0};
    GUITHREADINFO info = {sizeof(info)};
    if (!IsWindowVisible(w) || pid != (DWORD)context) return TRUE;
    GetGUIThreadInfo(thread, &info);
    GetClassNameW(w, name, ARRAYSIZE(name));
    GetWindowTextW(w, title, ARRAYSIZE(title));
    printf("WRITE pid=%lu class=%ls title=%ls w=%p active=%p focus=%p hung=%d\n",
           pid, name, title, w, info.hwndActive, info.hwndFocus, IsHungAppWindow(w));
    return TRUE;
}

static BOOL same_document(const write_ui *before, const write_ui *after)
{
    return before->main == after->main && before->document == after->document && before->page == after->page;
}

static BOOL ready(HDESK desktop, HANDLE launcher, write_ui *ui, BOOL saving, BOOL reopen)
{
    ULONGLONG deadline = GetTickCount64() + (saving ? 15000 : 20000);
    WCHAR title[128];
    do {
        if (WaitForSingleObject(launcher, 0) != WAIT_TIMEOUT) break;
        write_ui current = {ui->pid};
        if (!EnumDesktopWindows(desktop, top, (LPARAM)&current) || current.cpu_error) return FALSE;
        if (saving) {
            if (current.save && GetDlgItem(current.save, 1152) && GetDlgItem(current.save, IDOK) &&
                same_document(ui, &current)) {
                ui->save = current.save;
                return TRUE;
            }
        } else if (current.main && current.document && current.page &&
                   GetWindowTextW(current.main, title, ARRAYSIZE(title)) &&
                   (reopen ? wcsstr(_wcsupr(title), L"JOURNEY") != NULL :
                             !wcscmp(title, L"Write - (Untitled)"))) {
            if (!reopen) {
                WCHAR name[64];
                if (!GetClassNameW(current.main, name, ARRAYSIZE(name))) return FALSE;
                window_signature(current.main, name, title);
            }
            *ui = current;
            return TRUE;
        }
        Sleep(25);
    } while (GetTickCount64() < deadline);
    printf("Missing WRITE %s for worker %lu\n", saving ? "Save As" : reopen ? "reopen" : "document", ui->pid);
    return FALSE;
}

static BOOL type_text(HWND doc, const char *text)
{
    for (; *text; ++text)
        if (!PostMessageW(doc, WM_CHAR, (BYTE)*text, 1)) return FALSE;
    return TRUE;
}

static BOOL write_note(HDESK desktop, HANDLE launcher, write_ui *view, LPCWSTR file, BOOL reopen)
{
    if (!ready(desktop, launcher, view, FALSE, reopen)) return FALSE;
    write_ui ui = *view;
    DWORD_PTR reply;
    DWORD status;
    /* Original WRITE File > Save and Character > Enlarge Font. */
    if (reopen) {
        if (!type_text(ui.document, "Revised ")) return FALSE;
    } else if (!type_text(ui.document, "Note ") ||
               !PostMessageW(ui.main, WM_COMMAND, 4167, 0) ||
               !type_text(ui.document, "Title")) return FALSE;
    if (!PostMessageW(ui.main, WM_COMMAND, 4099, 0)) return FALSE;
    if (!reopen) {
        if (!ready(desktop, launcher, &ui, TRUE, FALSE) ||
            !SendMessageTimeoutW(GetDlgItem(ui.save, 1152), WM_SETTEXT, 0, (LPARAM)file,
                                 SMTO_ABORTIFHUNG, 5000, &reply) || !reply ||
            !PostMessageW(GetDlgItem(ui.save, IDOK), BM_CLICK, 0, 0)) return FALSE;
        ULONGLONG deadline = GetTickCount64() + 15000;
        while (IsWindow(ui.save) || GetFileAttributesW(file) == INVALID_FILE_ATTRIBUTES) {
            if (GetTickCount64() >= deadline || WaitForSingleObject(launcher, 0) != WAIT_TIMEOUT)
                return FALSE;
            Sleep(25);
        }
    }
    /* Check the very same document after Save As and again on reopen. */
    write_ui saved = {ui.pid};
    return EnumDesktopWindows(desktop, top, (LPARAM)&saved) && !saved.cpu_error &&
           same_document(&ui, &saved) &&
           PostMessageW(ui.main, WM_CLOSE, 0, 0) &&
           WaitForSingleObject(launcher, 20000) == WAIT_OBJECT_0 &&
           GetExitCodeProcess(launcher, &status) && !status && !IsWindow(ui.main);
}

int wmain(int argc, WCHAR **argv)
{
    WCHAR image[MAX_PATH], file[MAX_PATH], target[MAX_PATH];
    if (argc != 5 || wcsncmp(argv[4], L"NTVDMConsoleTest-", 17)) return 2;
    DWORD instance = wcstoul(argv[2], NULL, 10), worker = wcstoul(argv[3], NULL, 10);
    HDESK desktop = OpenDesktopW(argv[4], 0, FALSE,
        DESKTOP_READOBJECTS | DESKTOP_WRITEOBJECTS | DESKTOP_ENUMERATE);
    if (!instance || !worker || !desktop || !SetThreadDesktop(desktop) ||
        !observer_desktop_path_w(desktop, target)) return 3;
    if (swprintf_s(image, ARRAYSIZE(image), L"%ls\\system32\\run16.exe", argv[1]) < 0 ||
        swprintf_s(file, ARRAYSIZE(file), L"%ls\\JOURNEY.WRI", argv[1]) < 0 ||
        GetFileAttributesW(file) != INVALID_FILE_ATTRIBUTES) return 4;
    for (int round = 0; round < 2; round++) {
        WCHAR command[MAX_PATH * 3 + 48];
        STARTUPINFOW start = {sizeof(start)};
        PROCESS_INFORMATION launch;
        start.lpDesktop = target;
        if (swprintf_s(command, ARRAYSIZE(command), L"\"%ls\" --id=%lu --wait \"%ls\\WRITE.EXE\"%ls%ls",
                       image, instance, argv[1], round ? L" " : L"", round ? file : L"") < 0 ||
            !CreateProcessW(image, command, NULL, NULL, FALSE, CREATE_NO_WINDOW,
                            NULL, argv[1], &start, &launch)) return 5;
        CloseHandle(launch.hThread);
        write_ui view = {worker};
        BOOL done = write_note(desktop, launch.hProcess, &view, file, round);
        if (!done) EnumDesktopWindows(desktop, diagnose, (LPARAM)view.pid);
        CloseHandle(launch.hProcess);
        printf("WRITE worker=%lu reopen=%d closed=%d\n", view.pid, round, done);
        if (!done) return 6;
    }
    return 0;
}
