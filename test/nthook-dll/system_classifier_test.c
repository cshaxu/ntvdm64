/* The system owns binary detection. Supply only the missing suffix cases
 * in memory. Existing read-only DOS, WOW and native inputs use the real API. */
#include <stdio.h>
#include <wchar.h>
#include "nthook-dll/hook.h"

static BOOL nthook_dll_test_type(PCWSTR path, PDWORD type)
{
    if (!_wcsicmp(path,L"suffix.pif")) *type=SCS_PIF_BINARY;
    else if (!_wcsicmp(path,L"suffix.COM") || !_wcsicmp(path,L"suffix.exe")) *type=SCS_DOS_BINARY;
    else if (!_wcsicmp(path,L"suffix.bin")) { SetLastError(ERROR_BAD_EXE_FORMAT); return FALSE; }
    else return GetBinaryTypeW(path,type);
    return TRUE;
}
static DWORD nthook_dll_test_attributes(PCWSTR path)
{
    PCWSTR leaf=wcsrchr(path,L'\\');
    if (leaf && (!_wcsicmp(leaf+1,L"suffix.two words.com") || !_wcsicmp(leaf+1,L"suffix.COM")))
        return FILE_ATTRIBUTE_NORMAL;
    SetLastError(ERROR_FILE_NOT_FOUND);
    return INVALID_FILE_ATTRIBUTES;
}
#define GetBinaryTypeW nthook_dll_test_type
#define GetFileAttributesW nthook_dll_test_attributes
#include "nthook-dll/hook_classification.c"

static BOOL nthook_dll_test_check(PCWSTR path, DWORD expected, DWORD error)
{
    DWORD type = MAXDWORD;
    DWORD status = GetBinaryTypeW(path, &type) ? ERROR_SUCCESS : GetLastError();
    BOOL decision = nthook_dll_legacy_image(path, 0);
    DWORD query_error = GetLastError();
    BOOL legacy = expected == SCS_DOS_BINARY || expected == SCS_WOW_BINARY || expected == SCS_PIF_BINARY;
    if (status == error && type == expected && decision == legacy && (!error || query_error == error)) return TRUE;
    wprintf(L"FAIL %ls type=%lu error=%lu decision=%d query=%lu\n", path, type, status, decision, query_error);
    return FALSE;
}

int wmain(int argc, WCHAR **argv)
{
    WCHAR self[MAX_PATH], dll[MAX_PATH];
    DWORD native = sizeof(void *) == 8 ? SCS_64BIT_BINARY : SCS_32BIT_BINARY;
    if (argc != 5) return 2;
    if (!nthook_dll_test_check(argv[1], SCS_DOS_BINARY, 0) || !nthook_dll_test_check(argv[2], SCS_DOS_BINARY, 0) ||
        !nthook_dll_test_check(argv[3], SCS_DOS_BINARY, 0) || !nthook_dll_test_check(argv[4], SCS_WOW_BINARY, 0)) return 3;
    if (!GetModuleFileNameW(NULL, self, MAX_PATH) ||
        !GetModuleFileNameW(GetModuleHandleW(L"kernel32.dll"), dll, MAX_PATH)) return 4;
    if (!nthook_dll_test_check(self, native, 0) ||
        !nthook_dll_test_check(dll, MAXDWORD, ERROR_BAD_EXE_FORMAT)) return 5;
    if (!nthook_dll_test_check(L"suffix.COM", SCS_DOS_BINARY, 0) || !nthook_dll_test_check(L"suffix.pif", SCS_PIF_BINARY, 0) ||
        !nthook_dll_test_check(L"suffix.exe", SCS_DOS_BINARY, 0) || !nthook_dll_test_check(L"suffix.bin", MAXDWORD, ERROR_BAD_EXE_FORMAT) ||
        !nthook_dll_test_check(L"missing-classifier-input.exe", MAXDWORD, ERROR_FILE_NOT_FOUND)) return 6;
    static WCHAR path[NTHOOK_DLL_COMMAND_CAPACITY+128];
    PCWSTR tail=nthook_dll_image_tail(NULL,L"  .\\suffix.two words.com  /x \"a b\"",path);
    if(!tail || wcscmp(tail,L"/x \"a b\""))return 7;
    tail=nthook_dll_image_tail(L"suffix.COM",L"\"custom name\" /y",path);
    if(!tail || wcscmp(tail,L"/y"))return 8;
    /* Run the relative-name check beside the built image without copying it. */
    WCHAR *leaf = wcsrchr(self, L'\\');
    if (!leaf) return 9;
    *leaf++ = 0;
    if (!SetCurrentDirectoryW(self) || !nthook_dll_test_check(leaf, native, 0)) return 9;
    puts("PASS: system classifier guest formats, absolute/relative PE, DLL rejection, suffix policy, missing-file failure");
    return 0;
}
