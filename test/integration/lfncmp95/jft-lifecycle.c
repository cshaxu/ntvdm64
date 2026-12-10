#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* Public file/process APIs only: the ordinary driver has no test IOCTL. */
static HANDLE held[28];
static char self[MAX_PATH], command[MAX_PATH + 16], file[MAX_PATH];
static DWORD report[16], child_report[16];
static const char child_file[] = "C:\\WINDOWS\\TEMP\\JFTSTEP.BIN";
static const char parent_file[] = "C:\\WINDOWS\\TEMP\\JFTDONE.BIN";

static BOOL save(const char *name)
{
    DWORD written = 0;
    HANDLE f = CreateFileA(name, GENERIC_WRITE, FILE_SHARE_READ, 0,
        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE) return FALSE;
    BOOL ok = WriteFile(f, report, sizeof(report), &written, 0);
    return CloseHandle(f) && ok && written == sizeof(report);
}

static BOOL read_child(void)
{
    DWORD read = 0;
    HANDLE f = CreateFileA(child_file, GENERIC_READ, FILE_SHARE_READ, 0,
        OPEN_EXISTING, 0, 0);
    if (f == INVALID_HANDLE_VALUE) return FALSE;
    BOOL ok = ReadFile(f, child_report, sizeof(child_report), &read, 0);
    CloseHandle(f);
    return ok && read == sizeof(child_report) && child_report[0] == 0x4a46544c &&
        child_report[2] == 1 && child_report[3] == 28 && child_report[4] == 0 &&
        child_report[5] == 14 && child_report[10] == 28;
}

static void child(BOOL forced)
{
    for (unsigned i = 0; i < 28; ++i) {
        DWORD written = 0;
        lstrcpyA(file, "C:\\WINDOWS\\TEMP\\JFTM");
        char *digits = file + lstrlenA(file);
        digits[0] = (char)('0' + i / 10);
        digits[1] = (char)('0' + i % 10);
        digits[2] = 0;
        lstrcatA(file, ".TMP");
        held[i] = CreateFileA(file, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ,
            0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (held[i] == INVALID_HANDLE_VALUE) { report[4] = GetLastError(); break; }
        ++report[3];
        if (!WriteFile(held[i], &i, sizeof(i), &written, 0) || written != sizeof(i)) {
            report[4] = ERROR_WRITE_FAULT;
            break;
        }
        ++report[10];
    }
    for (unsigned i = 0; i < report[3]; i += 2)
        if (CloseHandle(held[i])) ++report[5];
    if (!save(child_file)) ExitProcess(1);
    if (forced) for (;;) Sleep(1000);
    ExitProcess(37); /* Odd handles are deliberately left to process teardown. */
}

void __stdcall entry(void)
{
    BOOL is_child = FALSE, forced = FALSE;
    const char *arguments = GetCommandLineA();
    for (unsigned i = 0; arguments[i]; ++i) {
        if (arguments[i] == '!') is_child = TRUE;
        if (arguments[i] == '?') forced = TRUE;
    }
    report[0] = 0x4a46544c;
    report[1] = GetCurrentProcessId();
    report[2] = is_child;
    if (is_child) child(forced);
    if (!GetModuleFileNameA(0, self, sizeof(self))) ExitProcess(1);
    for (unsigned i = 0; i < 80; ++i) {
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        for (unsigned j = 0; j < sizeof(si); ++j) ((volatile BYTE *)&si)[j] = 0;
        for (unsigned j = 0; j < sizeof(pi); ++j) ((volatile BYTE *)&pi)[j] = 0;
        si.cb = sizeof(si);
        lstrcpyA(command, self);
        lstrcatA(command, i == 79 ? " !?" : " !");
        SetLastError(0);
        if (!DeleteFileA(child_file) && GetLastError() != ERROR_FILE_NOT_FOUND) {
            report[4] = GetLastError();
            report[14] = 1; report[15] = i;
            break;
        }
        SetLastError(0);
        if (!CreateProcessA(self, command, 0, 0, FALSE, 0, 0, 0, &si, &pi)) {
            report[4] = GetLastError();
            report[14] = 2; report[15] = i;
            break;
        }
        if (i == 79) {
            unsigned waits;
            for (waits = 0; waits < 200 && !read_child(); ++waits) Sleep(50);
            report[9] = waits;
            report[8] = TerminateProcess(pi.hProcess, 42);
        }
        if (WaitForSingleObject(pi.hProcess, 60000) != WAIT_OBJECT_0) ++report[13];
        if (!GetExitCodeProcess(pi.hProcess, &report[i == 79 ? 7 : 6]) ||
            report[i == 79 ? 7 : 6] != (i == 79 ? 42u : 37u)) ++report[13];
        if (read_child()) report[11] += child_report[3];
        else ++report[12];
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        ++report[3];
    }
    if (!save(parent_file)) ExitProcess(1);
    ExitProcess(0);
}
