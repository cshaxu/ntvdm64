#include "cmd.h"

#include <cmdsvc.h>
#include "compat/include/guest_fs.h"
#include "compat/runtime/thread_lifecycle_interface.h"
#include <stdint.h>

BOOL fSoftpcRedirection;
BOOL fSoftpcRedirectionOnShellOut;

static BOOL fixture_notification;
static DWORD fixture_notification_count;

VOID nt_std_handle_notification(BOOL redirection)
{
    fixture_notification = redirection;
    ++fixture_notification_count;
}

VOID RcErrorDialogBox(DWORD error, PCHAR first, PCHAR second)
{
    (void)error;
    (void)first;
    (void)second;
}

VOID TerminateVDM(VOID)
{
}

/* This fixture owns a host-only temp directory. The guest path mapper is
 * covered by the private-drives fixture; these bind to real Win32 I/O. */
BOOL cmdCreateTempEnvironmentVar(LPSTR name, DWORD name_length, LPSTR buffer, DWORD size)
{
    DWORD length;
    if (!name || name[0] || name_length || size < 2) return FALSE;
    length = GetTempPathA(size - 1, buffer + 1);
    if (!length || length >= size - 1) return FALSE;
    buffer[0] = '=';
    return TRUE;
}

HANDLE compat_guest_fs_create_file_a(LPCSTR name, DWORD access, DWORD share,
    LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE template_file)
{
    return CreateFileA(name, access, share, security, disposition, flags, template_file);
}

BOOL compat_fs_DeleteFileA(LPCSTR name)
{
    return DeleteFileA(name);
}

UINT compat_guest_fs_get_temp_file_name_a(LPCSTR directory, LPCSTR prefix, UINT unique, LPSTR name)
{
    char temp[MAX_PATH];
    if (!GetTempPathA(sizeof(temp), temp) || lstrcmpiA(directory, temp)) ExitProcess(11);
    return GetTempFileNameA(directory, prefix, unique, name);
}

static USHORT fixture_ax;
static USHORT fixture_bx;
static USHORT fixture_cx;
static USHORT fixture_dx;
static ULONG fixture_carry;
USHORT getAX(VOID) { return fixture_ax; }
USHORT getBX(VOID) { return fixture_bx; }
USHORT getCX(VOID) { return fixture_cx; }
VOID setAX(USHORT value) { fixture_ax = value; }
VOID setBX(USHORT value) { fixture_bx = value; }
VOID setCX(USHORT value) { fixture_cx = value; }
VOID setDX(USHORT value) { fixture_dx = value; }
VOID setCF(ULONG value) { fixture_carry = value; }

static int expect_standard_handle(PREDIRCOMPLETE_INFO redirection,
    USHORT standard_handle, HANDLE expected)
{
    uint32_t observed;

    fixture_ax = (USHORT)((ULONG)(uintptr_t)redirection >> 16);
    fixture_bx = (USHORT)(ULONG)(uintptr_t)redirection;
    fixture_cx = standard_handle;
    fixture_dx = 0xffffu;
    fixture_carry = 1u;
    cmdGetStdHandle();
    observed = ((uint32_t)fixture_bx << 16) | fixture_cx;
    return fixture_carry == 0u && fixture_ax == 0u && fixture_dx == 0u &&
        observed == (uint32_t)(uintptr_t)expected;
}

/* Exercise the original worker creation and completion, without a session
 * bridge or a fake CreateThread provider. The runner bounds hangs. */
static int check_pipe(BOOL input)
{
    HANDLE reader, writer, file, thread;
    VDMINFO info = {0};
    PREDIRCOMPLETE_INFO redirection;
    USHORT mask;
    DWORD transferred, code;
    char bytes[4] = {0};
    if (!CreatePipe(&reader, &writer, NULL, 0)) return 0;
    if (input) info.StdIn = reader;
    else info.StdOut = writer;
    redirection = cmdCheckStandardHandles(&info, &mask);
    if (!redirection) return 0;
    fixture_ax = (USHORT)((uintptr_t)redirection >> 16);
    fixture_bx = (USHORT)(uintptr_t)redirection;
    fixture_cx = input ? HANDLE_STDIN : HANDLE_STDOUT;
    cmdGetStdHandle();
    if (fixture_carry) return 0;
    file = (HANDLE)(uintptr_t)(((uint32_t)fixture_bx << 16) | fixture_cx);
    thread = input ? redirection->ri_pPipeStdIn->hThread :
        redirection->ri_hStdOutThread;
    if (!WriteFile(input ? writer : file, "pipe", 4, &transferred, NULL) ||
        transferred != 4) return 0;
    if (input) CloseHandle(writer);
    else {
        /* The actual completion call signals the writer and closes the thread
         * handle. Only observe a duplicate, never touch the freed pipe. */
        HANDLE observer;
        if (!DuplicateHandle(GetCurrentProcess(), thread, GetCurrentProcess(),
            &observer, 0, FALSE, DUPLICATE_SAME_ACCESS)) return 0;
        if (!CloseHandle(file) || !cmdCheckCopyForRedirection(redirection, FALSE)) return 0;
        thread = observer;
    }
    if (WaitForSingleObject(thread, 5000) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(thread, &code) || code != 0) return 0;
    if (!ReadFile(input ? file : reader, bytes, 4, &transferred, NULL) ||
        transferred != 4 || memcmp(bytes, "pipe", 4)) return 0;
    if (input) return CloseHandle(file) && cmdCheckCopyForRedirection(redirection, FALSE);
    return CloseHandle(thread) && CloseHandle(reader);
}

int main(void)
{
    VDMINFO information;
    USHORT standard_handles;
    PREDIRCOMPLETE_INFO redirection;

    RtlZeroMemory(&information, sizeof(information));
    standard_handles = 0xffffu;
    redirection = cmdCheckStandardHandles(&information, &standard_handles);
    if (redirection != NULL || standard_handles != 0u || fSoftpcRedirection ||
        fixture_notification || fixture_notification_count != 1u)
        return 1;

    information.StdIn = CreateFileA("NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    information.StdOut = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    information.StdErr = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (information.StdIn == INVALID_HANDLE_VALUE || information.StdOut == INVALID_HANDLE_VALUE ||
        information.StdErr == INVALID_HANDLE_VALUE) return 2;
    redirection = cmdCheckStandardHandles(&information, &standard_handles);
    if (redirection == NULL || standard_handles != 7u ||
        !fSoftpcRedirection || !fixture_notification ||
        fixture_notification_count != 2u ||
        redirection->ri_hStdIn != information.StdIn ||
        redirection->ri_hStdOut != information.StdOut ||
        redirection->ri_hStdErr != information.StdErr)
        return 3;
    if (!expect_standard_handle(redirection, HANDLE_STDIN, information.StdIn))
        return 5;
    if (!expect_standard_handle(redirection, HANDLE_STDOUT, information.StdOut))
        return 6;
    if (!expect_standard_handle(redirection, HANDLE_STDERR, information.StdErr))
        return 7;
    if (!cmdCheckCopyForRedirection(redirection, FALSE) ||
        !CloseHandle(information.StdIn) || !CloseHandle(information.StdOut) || !CloseHandle(information.StdErr))
        return 8;
    if (!compat_runtime_thread_initialize()) return 9;
    if (!check_pipe(FALSE)) return 10;
    if (!check_pipe(TRUE)) return 12;
    return 0;
}
