/* Link the formal original cmdpif.obj; model only its incoming task/policy data.
 * Run the original OEM wrappers with an in-memory Windows namespace. */
#include "cmd.h"
#include <ctype.h>
#include <softpc.h>
#include <oemuni.h>
#include "nt_pif.h"
#include <stdint.h>
#include <wchar.h>
#include <ntrtl.h>
#include <nturtl.h>
#include "compat/include/guest_oem_bindings.h"
#include "compat/include/guest_drive_bindings.h"

static WCHAR mvdm_host_command_test_cwd[MAX_PATH];
static WCHAR mvdm_host_command_test_dir[MAX_PATH];
static BOOL mvdm_host_command_test_env;

static ULONG NTAPI mvdm_host_command_test_full(PCWSTR input, ULONG bytes, PWSTR output, PWSTR *part)
{
    WCHAR path[MAX_PATH];
    if (swprintf_s(path, MAX_PATH, L"%ls\\%ls", mvdm_host_command_test_cwd, input) < 0) return 0;
    return GetFullPathNameW(path, bytes / sizeof(WCHAR), output, part) * sizeof(WCHAR);
}

static DWORD WINAPI mvdm_host_command_test_attributes(PCWSTR name)
{
    PCWSTR leaf = wcsrchr(name, L'\\');
    if (!_wcsicmp(name, mvdm_host_command_test_dir)) return FILE_ATTRIBUTE_DIRECTORY;
    if (leaf && (!_wcsicmp(leaf, L"\\R\x00a3.COM") || !_wcsicmp(leaf, L"\\R\x00a3.TXT")))
        return FILE_ATTRIBUTE_NORMAL;
    SetLastError(ERROR_FILE_NOT_FOUND);
    return INVALID_FILE_ATTRIBUTES;
}

static DWORD WINAPI mvdm_host_command_test_short(PCWSTR input, PWSTR output, DWORD chars)
{
    DWORD len = (DWORD)wcslen(input);
    if (chars <= len) return len + 1;
    return wcscpy_s(output, chars, input) ? 0 : len;
}

static DWORD WINAPI mvdm_host_command_test_search(PCWSTR path, PCWSTR name, PCWSTR extension,
    DWORD chars, PWSTR output, PWSTR *part)
{
    WCHAR full[MAX_PATH];
    (void)extension;
    if (path && wcscmp(path, L".")) return 0;
    if (!mvdm_host_command_test_full(name, sizeof(full), full, NULL) ||
        mvdm_host_command_test_attributes(full) != FILE_ATTRIBUTE_NORMAL) return 0;
    return GetFullPathNameW(full, chars, output, part);
}

static NTSTATUS NTAPI mvdm_host_command_test_set_dir(PUNICODE_STRING name)
{
    return wcscpy_s(mvdm_host_command_test_cwd, MAX_PATH, name->Buffer) ? STATUS_INVALID_PARAMETER : 0;
}

static BOOL WINAPI mvdm_host_command_test_set_env(PCSTR name, PCSTR value)
{
    mvdm_host_command_test_env = !_stricmp(name, "=C:") && value && value[0] == 'C';
    return mvdm_host_command_test_env;
}

#define RtlGetFullPathName_U mvdm_host_command_test_full
#define RtlSetCurrentDirectory_U mvdm_host_command_test_set_dir
#define GetFileAttributesW mvdm_host_command_test_attributes
#define GetShortPathNameW mvdm_host_command_test_short
#define SearchPathW mvdm_host_command_test_search
#undef SetEnvironmentVariableA
#define SetEnvironmentVariableA mvdm_host_command_test_set_env
#include "../../../../src/mvdm-host/oemuni/file.c"
#include "../../../../src/mvdm-host/oemuni/process.c"

PIF_DATA pfdata;
ULONG DosSessionId;
BOOL IsFirstVDM, DontCheckDosBinaryType;
static int mvdm_host_command_test_message;
static BYTE mvdm_host_command_test_binary_type;
BYTE *pIsDosBinary = &mvdm_host_command_test_binary_type;
int RcMessageBox(USHORT id, CHAR *one, CHAR *two, ULONG options)
{ (void)one; (void)two; (void)options; mvdm_host_command_test_message = id; return 0; }
BOOL GetPIFData(PIF_DATA *data, char *name)
{ (void)data; (void)name; ExitProcess(92); return FALSE; }
DWORD cmdExpandEnvironmentStrings(PVDMENVBLK env, PCHAR input, PCHAR output, DWORD size)
{
    size_t bytes = strlen(input) + 1;
    (void)env;
    if (bytes > size) return (DWORD)bytes;
    memcpy(output, input, bytes);
    return (DWORD)bytes;
}
BOOL WINAPI MvdmSetConsoleTitleA(LPCSTR title)
{ (void)title; return TRUE; }
#define MVDM_HOST_COMMAND_TEST_CHECK(x) do { if (!(x)) { printf("S37_PIF_CALLER_FAIL line=%d error=%lu\n", __LINE__, GetLastError()); return 1; } } while (0)
int main(int argc, char **argv)
{
    WCHAR original[MAX_PATH] = L"C:\\WORK";
    CHAR app[MAX_PATH+1], command[128];
    char files[][8] = { "R\x9c.COM", "R\x9c.TXT" };
    VDMINFO info;
    int shortDirBytes;
    BOOL expectLong = argc == 2 && !strcmp(argv[1], "--expect-long-startdir");
    unsigned int row;
    MVDM_HOST_COMMAND_TEST_CHECK(argc == 1 || expectLong);
    MVDM_HOST_COMMAND_TEST_CHECK(GetOEMCP() == 437);
    if (expectLong) for (int i = 0; i < 8; ++i)
        MVDM_HOST_COMMAND_TEST_CHECK(!wcscat_s(original, MAX_PATH, L"\\longpath"));
    MVDM_HOST_COMMAND_TEST_CHECK(!wcscpy_s(mvdm_host_command_test_cwd, MAX_PATH, original));
    MVDM_HOST_COMMAND_TEST_CHECK(swprintf_s(mvdm_host_command_test_dir, MAX_PATH, L"%ls\\O37PIF\\D\x00a3", original) > 0);
    shortDirBytes = WideCharToMultiByte(CP_OEMCP, 0, mvdm_host_command_test_dir, -1, NULL, 0, NULL, NULL);
    MVDM_HOST_COMMAND_TEST_CHECK(shortDirBytes > 0);
    if (shortDirBytes - 1 > 64) {
        if (!expectLong) {
            fprintf(stderr, "PIF fixture requires an OEM short directory of at most 64 bytes\n");
            return 1;
        }
        memset(&pfdata, 0, sizeof(pfdata)); memset(&info, 0, sizeof(info));
        strcpy_s(app, sizeof(app), "TASK.PIF"); command[0] = 0;
        info.AppName = app; info.CmdLine = command;
        pfdata.StartDir = calloc(MAX_PATH+1, 1);
        pfdata.StartFile = calloc(MAX_PATH+1, 1);
        pfdata.CmdLine = calloc(MAX_PATH+1, 1);
        MVDM_HOST_COMMAND_TEST_CHECK(pfdata.StartDir && pfdata.StartFile && pfdata.CmdLine);
        strcpy_s(pfdata.StartDir, MAX_PATH+1, "O37PIF\\D\x9c");
        strcpy_s(pfdata.StartFile, MAX_PATH+1, files[0]);
        strcpy_s(pfdata.CmdLine, MAX_PATH+1, "argument");
        pfdata.SubSysId = SUBSYS_DOS; IsFirstVDM = TRUE;
        DosSessionId = 1; mvdm_host_command_test_message = 0; mvdm_host_command_test_binary_type = 1;
        cmdCheckForPIF(&info);
        MVDM_HOST_COMMAND_TEST_CHECK(mvdm_host_command_test_message == EG_PIF_STARTDIR_ERR && mvdm_host_command_test_binary_type == 1);
        MVDM_HOST_COMMAND_TEST_CHECK(!pfdata.StartDir && !pfdata.StartFile && !pfdata.CmdLine && !pfdata.WinTitle);
        puts("S37_ORIGINAL_PIF_LONG_STARTDIR_REJECT_OK");
        return 0;
    }
    MVDM_HOST_COMMAND_TEST_CHECK(!expectLong);
    for (row = 0; row < 5; ++row) {
        memset(&pfdata, 0, sizeof(pfdata)); memset(&info, 0, sizeof(info));
        strcpy_s(app, sizeof(app), row == 1 ? "KEEP.COM" : "TASK.PIF"); command[0] = 0;
        info.AppName = app; info.CmdLine = command;
        /* GetPIFData supplies expandable MAX_PATH+1 allocations, not strdup. */
        pfdata.StartDir = calloc(MAX_PATH+1, 1);
        pfdata.StartFile = calloc(MAX_PATH+1, 1);
        pfdata.CmdLine = calloc(MAX_PATH+1, 1);
        MVDM_HOST_COMMAND_TEST_CHECK(pfdata.StartDir && pfdata.StartFile && pfdata.CmdLine);
        strcpy_s(pfdata.StartDir, MAX_PATH+1, row == 2 ? "O37PIF\\ABSENT" : "O37PIF\\D\x9c");
        strcpy_s(pfdata.StartFile, MAX_PATH+1, row == 3 ? "P37NONE.COM" : files[row == 4]);
        strcpy_s(pfdata.CmdLine, MAX_PATH+1, "argument");
        pfdata.SubSysId = SUBSYS_DOS; IsFirstVDM = TRUE;
        DosSessionId = row == 1 ? 0 : 1; mvdm_host_command_test_message = 0; mvdm_host_command_test_binary_type = 1;
        cmdCheckForPIF(&info);
        MVDM_HOST_COMMAND_TEST_CHECK(!pfdata.StartDir && !pfdata.StartFile && !pfdata.CmdLine && !pfdata.WinTitle);
        if (row == 0) {
            WCHAR selected[MAX_PATH], expectedFile[MAX_PATH];
            MVDM_HOST_COMMAND_TEST_CHECK(!mvdm_host_command_test_message && mvdm_host_command_test_binary_type == 0 && info.AppLen == strlen(app)+1);
            MVDM_HOST_COMMAND_TEST_CHECK(!strcmp(command, "argument\r\n") && DontCheckDosBinaryType);
            /* Original caller deliberately selects the short directory spelling. */
            MVDM_HOST_COMMAND_TEST_CHECK(mvdm_host_command_test_env && !_wcsicmp(mvdm_host_command_test_cwd, mvdm_host_command_test_dir));
            MVDM_HOST_COMMAND_TEST_CHECK(MultiByteToWideChar(CP_OEMCP, 0, app, -1, selected, MAX_PATH));
            MVDM_HOST_COMMAND_TEST_CHECK(swprintf_s(expectedFile, MAX_PATH, L"%ls\\R\x00a3.COM", mvdm_host_command_test_dir) > 0);
            MVDM_HOST_COMMAND_TEST_CHECK(!_wcsicmp(selected, expectedFile));
        } else if (row == 1) {
            MVDM_HOST_COMMAND_TEST_CHECK(!mvdm_host_command_test_message && mvdm_host_command_test_binary_type == 1 && !strcmp(app, "KEEP.COM") && !command[0]);
            MVDM_HOST_COMMAND_TEST_CHECK(!wcscmp(mvdm_host_command_test_cwd, original));
        } else {
            MVDM_HOST_COMMAND_TEST_CHECK(mvdm_host_command_test_message == (row == 2 ? EG_PIF_STARTDIR_ERR :
                row == 3 ? EG_PIF_STARTFILE_ERR : EG_DOS_PROG_EXTENSION));
            MVDM_HOST_COMMAND_TEST_CHECK(mvdm_host_command_test_binary_type == 1);
        }
        MVDM_HOST_COMMAND_TEST_CHECK(!wcscpy_s(mvdm_host_command_test_cwd, MAX_PATH, original));
    }
    puts("S37_ORIGINAL_PIF_CALLER_OEM_PATH_ERRORS_CLEANUP_OK");
    return 0;
}
