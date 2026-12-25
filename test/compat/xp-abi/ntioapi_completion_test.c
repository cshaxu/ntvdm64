#define WIN32_NO_STATUS
#include <windows.h>
#include <winternl.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "compat/xp-abi/ntioapi.h"

typedef struct compat_xp_abi_test_completion {
    IO_STATUS_BLOCK *status;
    BOOL delivered;
} compat_xp_abi_test_completion;

static VOID NTAPI compat_xp_abi_test_directory_apc(PVOID context, PIO_STATUS_BLOCK status, ULONG reserved)
{
    compat_xp_abi_test_completion *call = context;
    (void)reserved;
    call->delivered = status == call->status;
}

static BOOL compat_xp_abi_test_query_directory(HANDLE directory, HANDLE event, BOOL use_apc)
{
    static WCHAR name[] = L"fixture.txt";
    volatile union {
        FILE_BOTH_DIR_INFORMATION row;
        BYTE buffer[512];
    } result;
    UNICODE_STRING filter = { sizeof(name) - sizeof(WCHAR), sizeof(name), name };
    volatile IO_STATUS_BLOCK status = { STATUS_UNSUCCESSFUL, 0 };
    compat_xp_abi_test_completion call = { (PIO_STATUS_BLOCK)&status, FALSE };
    NTSTATUS code;
    WCHAR reported[ARRAYSIZE(name) - 1];

    if (event) ResetEvent(event);
    code = NtQueryDirectoryFile(directory, event, use_apc ? compat_xp_abi_test_directory_apc : NULL,
        use_apc ? &call : NULL, (PIO_STATUS_BLOCK)&status, (PVOID)result.buffer, sizeof(result.buffer),
        FileBothDirectoryInformation, TRUE, &filter, TRUE);
    if (code == STATUS_PENDING && (!event || WaitForSingleObject(event, 5000) != WAIT_OBJECT_0)) {
        CancelIoEx(directory, NULL);
        WaitForSingleObject(event ? event : directory, INFINITE);
        return FALSE;
    }
    if (code < 0) {
        printf("directory query (%s): status %08lx\n", use_apc ? "APC" : "event", (ULONG)code);
        return FALSE;
    }
    if (use_apc && !call.delivered)
        SleepEx(5000, TRUE);
    if (status.Status != STATUS_SUCCESS || status.Information > sizeof(result.buffer) ||
            status.Information < (ULONG_PTR)FIELD_OFFSET(FILE_BOTH_DIR_INFORMATION, FileName) + filter.Length)
        return FALSE;
    if (use_apc && !call.delivered) {
        printf("directory query completed without APC notification: status %08lx\n", (ULONG)code);
        return FALSE;
    }
    /* Check asynchronous status and callback identity, and validate the
     * directory payload on the synchronous handle used by the DEM path. */
    if (event) return TRUE;
    if (result.row.FileNameLength != filter.Length) {
        printf("synchronous directory result: status %08lx completion %08lx bytes %lu name %lu\n",
            (ULONG)code, (ULONG)status.Status,
            (ULONG)status.Information, result.row.FileNameLength);
        return FALSE;
    }
    for (unsigned index = 0; index < ARRAYSIZE(reported); ++index)
        reported[index] = result.row.FileName[index];
    if (memcmp(reported, name, filter.Length) != 0) return FALSE;
    return TRUE;
}

int wmain(int argc, wchar_t **argv)
{
    WCHAR directory_path[MAX_PATH], file_path[MAX_PATH];
    IO_STATUS_BLOCK invalid = { STATUS_UNSUCCESSFUL, 0 };
    BYTE unused[64];
    HANDLE directory = INVALID_HANDLE_VALUE, synchronous = INVALID_HANDLE_VALUE, file, event = NULL;
    unsigned checks = 0, failures = 0;
    if (argc != 2 || !GetTempFileNameW(argv[1], L"nio", 0, directory_path))
        return 2;
    if (!DeleteFileW(directory_path) || !CreateDirectoryW(directory_path, NULL))
        return 2;
    if (swprintf_s(file_path, ARRAYSIZE(file_path), L"%ls\\fixture.txt", directory_path) < 0) {
        RemoveDirectoryW(directory_path);
        return 2;
    }
    file = CreateFileW(file_path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) goto cleanup;
    CloseHandle(file);
    directory = CreateFileW(directory_path, FILE_LIST_DIRECTORY, FILE_SHARE_READ,
        NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, NULL);
    synchronous = CreateFileW(directory_path, FILE_LIST_DIRECTORY, FILE_SHARE_READ,
        NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (directory == INVALID_HANDLE_VALUE || synchronous == INVALID_HANDLE_VALUE || !event) goto cleanup;
    checks = 4;
    if (!compat_xp_abi_test_query_directory(directory, event, FALSE)) { puts("FAIL event query"); ++failures; }
    if (!compat_xp_abi_test_query_directory(directory, event, TRUE)) { puts("FAIL APC query"); ++failures; }
    if (!compat_xp_abi_test_query_directory(synchronous, NULL, FALSE)) { puts("FAIL synchronous directory result"); ++failures; }
    if (NT_SUCCESS(NtQueryDirectoryFile(INVALID_HANDLE_VALUE, NULL, NULL, NULL,
            &invalid, unused, sizeof(unused), FileBothDirectoryInformation, TRUE, NULL, TRUE))) {
        puts("FAIL invalid handle");
        ++failures;
    }
cleanup:
    if (event) CloseHandle(event);
    if (synchronous != INVALID_HANDLE_VALUE) CloseHandle(synchronous);
    if (directory != INVALID_HANDLE_VALUE) CloseHandle(directory);
    DeleteFileW(file_path);
    RemoveDirectoryW(directory_path);
    if (!checks) return 2;
    printf("ntioapi completion: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}
