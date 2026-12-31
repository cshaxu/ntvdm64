#include <windows.h>
#include <stdio.h>

static const WCHAR lib_win32_file_test_name[] = L"result.bin";
static char lib_win32_file_test_failure;
static DWORD lib_win32_file_test_creation;
static const char *lib_win32_file_test_sequence;
static BOOL lib_win32_file_test_valid;

static BOOL lib_win32_file_test_step(char operation, BOOL valid)
{
    if (!valid || *lib_win32_file_test_sequence != operation) lib_win32_file_test_valid = FALSE;
    else ++lib_win32_file_test_sequence;
    return lib_win32_file_test_failure != operation;
}

static HANDLE lib_win32_file_test_create(PCWSTR path, DWORD access, DWORD share,
    LPSECURITY_ATTRIBUTES sa, DWORD creation, DWORD flags, HANDLE source)
{
    BOOL valid = path == lib_win32_file_test_name && access == GENERIC_WRITE && !share && !sa &&
        creation == lib_win32_file_test_creation && flags == FILE_ATTRIBUTE_NORMAL && !source;
    return lib_win32_file_test_step('O', valid) ? (HANDLE)1 : INVALID_HANDLE_VALUE;
}

static BOOL lib_win32_file_test_write(HANDLE h, LPCVOID bytes, DWORD size, DWORD *written, LPOVERLAPPED io)
{
    *written = lib_win32_file_test_failure == 'S' ? size - 1 : size;
    return lib_win32_file_test_step('W', h == (HANDLE)1 && bytes == lib_win32_file_test_name &&
        size == sizeof(lib_win32_file_test_name) && !io);
}

static BOOL lib_win32_file_test_flush(HANDLE h) { return lib_win32_file_test_step('F', h == (HANDLE)1); }
static BOOL lib_win32_file_test_close(HANDLE h) { return lib_win32_file_test_step('C', h == (HANDLE)1); }
static BOOL lib_win32_file_test_delete(PCWSTR p) { return lib_win32_file_test_step('D', p == lib_win32_file_test_name); }

#define CreateFileW lib_win32_file_test_create
#define WriteFile lib_win32_file_test_write
#define FlushFileBuffers lib_win32_file_test_flush
#define CloseHandle lib_win32_file_test_close
#define DeleteFileW lib_win32_file_test_delete
#include "lib-win32/file/output_interface.h"

int main(void)
{
    /* O=open W=write F=flush C=close D=delete. S injects a short successful write. */
    static const struct { DWORD creation; BOOL flush; char failure; const char *steps; } cases[] = {
        {CREATE_NEW, TRUE, 0, "OWFC"}, {CREATE_ALWAYS, FALSE, 0, "OWC"},
        {CREATE_NEW, TRUE, 'O', "O"}, {CREATE_NEW, TRUE, 'W', "OWCD"},
        {CREATE_NEW, TRUE, 'S', "OWCD"}, {CREATE_NEW, TRUE, 'F', "OWFCD"},
        {CREATE_NEW, FALSE, 'C', "OWCD"}, {CREATE_ALWAYS, FALSE, 'C', "OWC"},
        {CREATE_ALWAYS, FALSE, 'W', "OWCD"}
    };
    for (unsigned i = 0; i < ARRAYSIZE(cases); ++i) {
        lib_win32_file_test_creation = cases[i].creation;
        lib_win32_file_test_failure = cases[i].failure;
        lib_win32_file_test_sequence = cases[i].steps;
        lib_win32_file_test_valid = TRUE;
        BOOL ok = lib_win32_file_write_exclusive(lib_win32_file_test_name, lib_win32_file_test_name,
            sizeof(lib_win32_file_test_name), cases[i].creation, cases[i].flush);
        if (ok != !cases[i].failure || !lib_win32_file_test_valid || *lib_win32_file_test_sequence) {
            fprintf(stderr, "output case %u failed\n", i);
            return 1;
        }
    }
#ifdef _WIN64
    if (lib_win32_file_write_exact((HANDLE)1, NULL, (size_t)MAXDWORD + 1) || !lib_win32_file_test_valid) return 2;
#endif
    return 0;
}
