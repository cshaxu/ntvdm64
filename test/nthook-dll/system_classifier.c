/* Check the launcher's system classification and the hook's actual decision
 * on the same resolved images. The runner supplies a private working directory. */
#include <stdio.h>
#include <wchar.h>
#include "nthook-dll/hook.h"

static BOOL check(PCWSTR path, DWORD expected, DWORD error)
{
    DWORD type = MAXDWORD, accepted = MAXDWORD;
    DWORD status = GetBinaryTypeW(path, &type) ? ERROR_SUCCESS : GetLastError();
    DWORD decision = nthook_legacy_type_flags(path, 0, &accepted);
    BOOL native = expected == SCS_32BIT_BINARY || expected == SCS_64BIT_BINARY;
    if (status == error && type == expected &&
        decision == (native ? ERROR_NOT_SUPPORTED : error) &&
        accepted == (native ? MAXDWORD : expected)) return TRUE;
    wprintf(L"FAIL %ls type=%lu error=%lu decision=%lu accepted=%lu\n",
        path, type, status, decision, accepted);
    return FALSE;
}

int wmain(int argc, WCHAR **argv)
{
    WCHAR self[MAX_PATH], dll[MAX_PATH];
    DWORD native = sizeof(void *) == 8 ? SCS_64BIT_BINARY : SCS_32BIT_BINARY;
    if (argc != 5) return 2;
    if (!check(argv[1], SCS_DOS_BINARY, 0) || !check(argv[2], SCS_DOS_BINARY, 0) ||
        !check(argv[3], SCS_DOS_BINARY, 0) || !check(argv[4], SCS_WOW_BINARY, 0)) return 3;
    if (!GetModuleFileNameW(NULL, self, MAX_PATH) ||
        !GetModuleFileNameW(GetModuleHandleW(L"kernel32.dll"), dll, MAX_PATH)) return 4;
    if (!check(self, native, 0) || !check(wcsrchr(self, L'\\') + 1, native, 0) ||
        !check(dll, MAXDWORD, ERROR_BAD_EXE_FORMAT)) return 5;
    if (!check(L"suffix.COM", SCS_DOS_BINARY, 0) || !check(L"suffix.pif", SCS_PIF_BINARY, 0) ||
        !check(L"suffix.exe", SCS_DOS_BINARY, 0) || !check(L"suffix.bin", MAXDWORD, ERROR_BAD_EXE_FORMAT) ||
        !check(L"missing-classifier-input.exe", MAXDWORD, ERROR_FILE_NOT_FOUND)) return 6;
    static WCHAR path[NTHOOK_COMMAND_CAPACITY+128];
    PCWSTR tail=nthook_image_tail(NULL,L"  .\\suffix.two words.com  /x \"a b\"",path);
    if(!tail || wcscmp(tail,L"/x \"a b\""))return 7;
    tail=nthook_image_tail(L"suffix.COM",L"\"custom name\" /y",path);
    if(!tail || wcscmp(tail,L"/y"))return 8;
    puts("PASS: system classifier guest formats, absolute/relative PE, DLL rejection, suffix policy, missing-file failure");
    return 0;
}
