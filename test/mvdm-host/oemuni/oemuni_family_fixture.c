#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "oemuni.h"

#define MVDM_HOST_OEMUNI_TEST_CHECK(x) do { if (!(x)) { printf("S37_FAMILY_FAIL line=%d error=%lu\n", __LINE__, GetLastError()); return 1; } } while (0)
int main(void)
{
    CHAR cwd[MAX_PATH], path[MAX_PATH], temp[MAX_PATH], short_path[MAX_PATH];
    CHAR root[4], volume[MAX_PATH], fs[MAX_PATH], computer[MAX_COMPUTERNAME_LENGTH+1];
    CHAR first[] = "a\x82.dat", second[] = "b\x82.dat", third[] = "c\x82.dat";
    CHAR contents[3];
    CHAR *part;
    WCHAR original[MAX_PATH];
    HANDLE file, find;
    WIN32_FIND_DATAA data;
    DWORD n, count, serial, max_component, flags, sectors, bytes, free_clusters, total;
    MVDM_HOST_OEMUNI_TEST_CHECK(GetOEMCP() == 437);
    MVDM_HOST_OEMUNI_TEST_CHECK(GetCurrentDirectoryW(MAX_PATH, original));
    MVDM_HOST_OEMUNI_TEST_CHECK(CreateDirectoryOem("O37CASE", NULL));
    MVDM_HOST_OEMUNI_TEST_CHECK(SetCurrentDirectoryOem("O37CASE"));
    MVDM_HOST_OEMUNI_TEST_CHECK(GetCurrentDirectoryOem(sizeof(cwd), cwd) == strlen(cwd));
    memset(path, 0x5a, sizeof(path));
    MVDM_HOST_OEMUNI_TEST_CHECK(GetCurrentDirectoryOem(1, path) == strlen(cwd)+1 && path[1] == 0x5a);
    file = CreateFileOem(first, GENERIC_READ|GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    MVDM_HOST_OEMUNI_TEST_CHECK(file != INVALID_HANDLE_VALUE);
    MVDM_HOST_OEMUNI_TEST_CHECK(WriteFile(file, "OEM", 3, &n, NULL) && n == 3 && CloseHandle(file));
    file = CreateFileOem(first, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                         NULL, OPEN_EXISTING, 0, NULL);
    MVDM_HOST_OEMUNI_TEST_CHECK(file != INVALID_HANDLE_VALUE);
    MVDM_HOST_OEMUNI_TEST_CHECK(ReadFile(file, contents, sizeof(contents), &n, NULL) && n == sizeof(contents) &&
          !memcmp(contents, "OEM", sizeof(contents)) && CloseHandle(file));
    puts("S37_OEM_OPEN_EXISTING_READ_OK");
    MVDM_HOST_OEMUNI_TEST_CHECK(MoveFileOem(first, second));
    MVDM_HOST_OEMUNI_TEST_CHECK(MoveFileExOem(second, third, 0));
    MVDM_HOST_OEMUNI_TEST_CHECK(SetFileAttributesOem(third, FILE_ATTRIBUTE_READONLY));
    flags = GetFileAttributesOem(third);
    MVDM_HOST_OEMUNI_TEST_CHECK(flags != INVALID_FILE_ATTRIBUTES && (flags & FILE_ATTRIBUTE_READONLY));
    MVDM_HOST_OEMUNI_TEST_CHECK(SetFileAttributesOem(third, FILE_ATTRIBUTE_NORMAL));
    file = CreateFileOem(first, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    MVDM_HOST_OEMUNI_TEST_CHECK(file != INVALID_HANDLE_VALUE && CloseHandle(file));
    find = FindFirstFileOem("*.dat", &data);
    MVDM_HOST_OEMUNI_TEST_CHECK(find != INVALID_HANDLE_VALUE);
    count = 0;
    do {
        MVDM_HOST_OEMUNI_TEST_CHECK(!strcmp(data.cFileName, first) || !strcmp(data.cFileName, third));
        ++count;
    } while (FindNextFileOem(find, &data));
    MVDM_HOST_OEMUNI_TEST_CHECK(GetLastError() == ERROR_NO_MORE_FILES && count == 2 && FindClose(find));
    MVDM_HOST_OEMUNI_TEST_CHECK(SearchPathOem(".", third, NULL, sizeof(path), path, &part) > 0);
    MVDM_HOST_OEMUNI_TEST_CHECK(part && !strcmp(part, third));
    MVDM_HOST_OEMUNI_TEST_CHECK(GetShortPathNameOem(path, short_path, sizeof(short_path)) > 0);
    MVDM_HOST_OEMUNI_TEST_CHECK(GetFileAttributesOem(short_path) != INVALID_FILE_ATTRIBUTES);
    MVDM_HOST_OEMUNI_TEST_CHECK(DeleteFileOem(first) && DeleteFileOem(third));
    SetLastError(0);
    MVDM_HOST_OEMUNI_TEST_CHECK(!DeleteFileOem(third) && GetLastError() == ERROR_FILE_NOT_FOUND);
    puts("S37_OEM_ENUM_SEARCH_RENAME_DELETE_DIRECTORY_OK");

    MVDM_HOST_OEMUNI_TEST_CHECK(SetEnvironmentVariableOem("TEMP", cwd) && SetEnvironmentVariableOem("TMP", cwd));
    MVDM_HOST_OEMUNI_TEST_CHECK(GetTempPathOem(sizeof(path), path) > 0);
    MVDM_HOST_OEMUNI_TEST_CHECK(GetTempFileNameOem(".", "OEM", 0, temp));
    MVDM_HOST_OEMUNI_TEST_CHECK(GetFileAttributesOem(temp) != INVALID_FILE_ATTRIBUTES && DeleteFileOem(temp));
    MVDM_HOST_OEMUNI_TEST_CHECK(GetSystemDirectoryOem(path, sizeof(path)) > 0);
    MVDM_HOST_OEMUNI_TEST_CHECK(GetWindowsDirectoryOem(path, sizeof(path)) > 0);
    memcpy(root, cwd, 3); root[3] = 0;
    MVDM_HOST_OEMUNI_TEST_CHECK(GetDriveTypeOem(root) == GetDriveTypeA(root));
    MVDM_HOST_OEMUNI_TEST_CHECK(GetDiskFreeSpaceOem(root, &sectors, &bytes, &free_clusters, &total));
    MVDM_HOST_OEMUNI_TEST_CHECK(sectors && bytes && total && free_clusters <= total);
    MVDM_HOST_OEMUNI_TEST_CHECK(GetVolumeInformationOem(root, volume, sizeof(volume), &serial,
        &max_component, &flags, fs, sizeof(fs)) && fs[0] && max_component);
    n = sizeof(computer);
    MVDM_HOST_OEMUNI_TEST_CHECK(GetComputerNameOem(computer, &n) && n && n == strlen(computer));
    OutputDebugStringOem("S37 OEM debug conversion witness");
    MVDM_HOST_OEMUNI_TEST_CHECK(!RemoveFontResourceOem("S37-NO-SUCH-FONT.FON"));
    puts("S37_OEM_TEMP_SYSTEM_VOLUME_COMPUTER_NEGATIVE_FONT_OK");
    MVDM_HOST_OEMUNI_TEST_CHECK(SetCurrentDirectoryW(original));
    MVDM_HOST_OEMUNI_TEST_CHECK(RemoveDirectoryOem("O37CASE"));
    return 0;
}
