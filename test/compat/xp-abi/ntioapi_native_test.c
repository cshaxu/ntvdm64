#define WIN32_NO_STATUS
#include <windows.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#include <winternl.h>
#include "compat/xp-abi/ntioapi.h"
#include "compat/include/dem_restart_hint.h"

_Static_assert(FIELD_OFFSET(IO_STATUS_BLOCK, Status) == 0 &&
    FIELD_OFFSET(IO_STATUS_BLOCK, Pointer) == 0, "XP status/pointer union");
_Static_assert(FIELD_OFFSET(IO_STATUS_BLOCK, Information) == sizeof(PVOID) &&
    sizeof(((IO_STATUS_BLOCK *)0)->Information) == sizeof(ULONG_PTR) &&
    sizeof(IO_STATUS_BLOCK) == 2 * sizeof(PVOID), "XP pointer-sized completion information");
_Static_assert(sizeof(((FILE_BOTH_DIR_INFORMATION *)0)->ShortName) == 12 * sizeof(WCHAR),
    "FILE_BOTH_DIR_INFORMATION source layout");
_Static_assert(FIELD_OFFSET(FILE_FS_DEVICE_INFORMATION, Characteristics) == sizeof(DEVICE_TYPE) &&
    sizeof(FILE_FS_DEVICE_INFORMATION) == 2 * sizeof(ULONG),
    "FILE_FS_DEVICE_INFORMATION source layout");

int main(void)
{
    IO_STATUS_BLOCK status;
    FILE_FS_DEVICE_INFORMATION device;
    NTSTATUS result;
    NTSTATUS (NTAPI *directory)(HANDLE, HANDLE, PIO_APC_ROUTINE, PVOID,
        PIO_STATUS_BLOCK, PVOID, ULONG, ADAPTER_FILE_INFORMATION_CLASS,
        BOOLEAN, PUNICODE_STRING, BOOLEAN) = NtQueryDirectoryFile;
    NTSTATUS (NTAPI *volume)(HANDLE, PIO_STATUS_BLOCK, PVOID, ULONG,
        ADAPTER_FS_INFORMATION_CLASS) = NtQueryVolumeInformationFile;
    if (directory == 0 || volume == 0) return 1;
    {
        DEM_RESTART_HINT hint;
        FILE_BOTH_DIR_INFORMATION entry = {0};
        PVOID next = NULL;
        DemCaptureRestartHint(&hint, NULL);
        if (hint.Length) return 2;
        entry.FileIndex = 7; entry.FileNameLength = sizeof(WCHAR);
        entry.FileName[0] = L'A';
        DemCaptureRestartHint(&hint, &entry);
        if (hint.Index != 7 || hint.Length != sizeof(WCHAR) || hint.Name[0] != L'A') return 3;
        result = DemFindRestartHint(&hint, INVALID_HANDLE_VALUE, &entry, sizeof(entry), &next);
        /* -1 is also the current-process pseudo handle. The kernel may report
         * type mismatch rather than invalid handle; preserve its exact result. */
        {
            typedef NTSTATUS (NTAPI *compat_xp_abi_test_native_query)(HANDLE,HANDLE,PIO_APC_ROUTINE,PVOID,
                PVOID,PVOID,ULONG,ULONG,BOOLEAN,PUNICODE_STRING,BOOLEAN);
            ULONG_PTR native_status[2];
            compat_xp_abi_test_native_query query=(compat_xp_abi_test_native_query)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryDirectoryFile");
            if (!query || NT_SUCCESS(result) || next != NULL ||
                result != query(INVALID_HANDLE_VALUE,NULL,NULL,NULL,native_status,
                    &entry,sizeof(entry),3,FALSE,NULL,TRUE)) return 4;
        }
    }
    result = NtQueryVolumeInformationFile(INVALID_HANDLE_VALUE, &status,
        &device, sizeof(device), FileFsDeviceInformation);
    if (result == STATUS_NOT_IMPLEMENTED) return 5;
    {
        static WCHAR absent[] = L"\\DosDevices\\mvdm-no-such-storage-endpoint";
        UNICODE_STRING name = {sizeof(absent) - sizeof(WCHAR), sizeof(absent), absent};
        OBJECT_ATTRIBUTES attributes = {sizeof(attributes), NULL, &name, 0, NULL, NULL};
        typedef NTSTATUS (NTAPI *compat_xp_abi_test_native_open)(PHANDLE, ACCESS_MASK,
            POBJECT_ATTRIBUTES, PVOID, ULONG, ULONG);
        compat_xp_abi_test_native_open open = (compat_xp_abi_test_native_open)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtOpenFile");
        ULONG_PTR native_status[2];
        HANDLE facade_file, native_file;
        NTSTATUS expected;

        if (!open) return 6;
        expected = open(&native_file, FILE_READ_ATTRIBUTES, &attributes, native_status, 0, 0);
        if (NT_SUCCESS(expected)) { CloseHandle(native_file); return 7; }
        result = NtOpenFile(&facade_file, FILE_READ_ATTRIBUTES, &attributes, &status, 0, 0);
        if (NT_SUCCESS(result)) { CloseHandle(facade_file); return 8; }
        if (result != expected) return 9;
    }
    return 0;
}
