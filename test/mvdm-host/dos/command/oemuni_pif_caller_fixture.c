/* Link the formal original cmdpif.obj; model only its incoming task/policy data.
 * Use the real OEM and drive resolver over in-memory files. */
#include "cmd.h"
#include <ctype.h>
#include <softpc.h>
#include <oemuni.h>
#include "nt_pif.h"
#include <stdint.h>
#include <wchar.h>
#include "compat/include/guest_fs.h"
#define UNIT_FS_DECLARATIONS_ONLY
#include "../../../support/unit/mock_fs.h"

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
    WCHAR original[MAX_PATH], actual[MAX_PATH], expected[MAX_PATH], shortName[MAX_PATH];
    WCHAR shortDir[MAX_PATH];
    CHAR app[MAX_PATH+1], command[128];
    char files[][8] = { "R\x9c.COM", "R\x9c.TXT" };
    VDMINFO info;
    HANDLE file;
    DWORD shortDirChars;
    int shortDirBytes;
    BOOL expectLong = argc == 2 && !strcmp(argv[1], "--expect-long-startdir");
    unsigned int row;
    MVDM_HOST_COMMAND_TEST_CHECK(argc == 1 || expectLong);
    compat_guest_fs_drives *map=NULL;
    MVDM_HOST_COMMAND_TEST_CHECK(unit_directory(L"X:\\pif",NULL));
    MVDM_HOST_COMMAND_TEST_CHECK(unit_profile(L"Drives",L"C",L"X:\\pif",L"pif.ini"));
    MVDM_HOST_COMMAND_TEST_CHECK(!compat_guest_fs_drives_open(L"pif.ini",&map) && map);
    compat_guest_fs_bind(map);
    MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\"));
    if (expectLong) for (int i=0;i<8;++i) {
        MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_create_directory_w(L"longpath",NULL));
        MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"longpath"));
    }
    MVDM_HOST_COMMAND_TEST_CHECK(GetOEMCP() == 437 && compat_guest_fs_get_current_directory_w(MAX_PATH, original));
    MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_create_directory_w(L"O37PIF", NULL));
    MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_create_directory_w(L"O37PIF\\D\x00a3", NULL));
    MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_get_full_path_name_w(L"O37PIF\\D\x00a3", MAX_PATH, expected, NULL));
    /* cmdCheckForPIF retains the original 64-byte short-startup-directory
     * limit. Report an unsuitable test location before testing the caller. */
    shortDirChars = compat_guest_fs_get_short_path_name_w(expected, shortDir, MAX_PATH);
    MVDM_HOST_COMMAND_TEST_CHECK(shortDirChars && shortDirChars < MAX_PATH);
    shortDirBytes = WideCharToMultiByte(CP_OEMCP, 0, shortDir, -1, NULL, 0, NULL, NULL);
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
        MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_remove_directory_w(expected) && compat_guest_fs_remove_directory_w(L"O37PIF"));
        compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(map);
        puts("S37_ORIGINAL_PIF_LONG_STARTDIR_REJECT_OK");
        return 0;
    }
    MVDM_HOST_COMMAND_TEST_CHECK(!expectLong);
    MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_set_current_directory_w(expected));
    for (row = 0; row < 2; ++row) {
        file = CreateFileOem(files[row], GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
        MVDM_HOST_COMMAND_TEST_CHECK(file != INVALID_HANDLE_VALUE && unit_close(file));
    }
    MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_get_short_path_name_w(L"R\x00a3.COM", shortName, MAX_PATH));
    MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_set_current_directory_w(original));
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
        MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_get_current_directory_w(MAX_PATH, actual));
        if (row == 0) {
            WCHAR selected[MAX_PATH], expectedFile[MAX_PATH];
            MVDM_HOST_COMMAND_TEST_CHECK(!mvdm_host_command_test_message && mvdm_host_command_test_binary_type == 0 && info.AppLen == strlen(app)+1);
            MVDM_HOST_COMMAND_TEST_CHECK(!strcmp(command, "argument\r\n") && DontCheckDosBinaryType);
            /* Original caller deliberately selects the short directory spelling. */
            MVDM_HOST_COMMAND_TEST_CHECK(!_wcsicmp(actual, shortDir));
            MVDM_HOST_COMMAND_TEST_CHECK(MultiByteToWideChar(CP_OEMCP, 0, app, -1, selected, MAX_PATH));
            MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_get_full_path_name_w(shortName, MAX_PATH, expectedFile, NULL));
            MVDM_HOST_COMMAND_TEST_CHECK(!_wcsicmp(selected, expectedFile));
        } else if (row == 1) {
            MVDM_HOST_COMMAND_TEST_CHECK(!mvdm_host_command_test_message && mvdm_host_command_test_binary_type == 1 && !strcmp(app, "KEEP.COM") && !command[0]);
            MVDM_HOST_COMMAND_TEST_CHECK(!wcscmp(actual, original));
        } else {
            MVDM_HOST_COMMAND_TEST_CHECK(mvdm_host_command_test_message == (row == 2 ? EG_PIF_STARTDIR_ERR :
                row == 3 ? EG_PIF_STARTFILE_ERR : EG_DOS_PROG_EXTENSION));
            MVDM_HOST_COMMAND_TEST_CHECK(mvdm_host_command_test_binary_type == 1);
        }
        MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_set_current_directory_w(original));
    }
    MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_set_current_directory_w(expected));
    MVDM_HOST_COMMAND_TEST_CHECK(DeleteFileOem(files[0]) && DeleteFileOem(files[1]));
    MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_set_current_directory_w(original));
    MVDM_HOST_COMMAND_TEST_CHECK(compat_guest_fs_remove_directory_w(expected) && compat_guest_fs_remove_directory_w(L"O37PIF"));
    compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(map);
    puts("S37_ORIGINAL_PIF_CALLER_OEM_PATH_ERRORS_CLEANUP_OK");
    return 0;
}
