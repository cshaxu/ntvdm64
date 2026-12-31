#include "compat/xp-abi/nt.h"
#include "compat/include/dem_restart_hint.h"
#include "compat/xp-abi/basemsg.h"
#include "compat/base/base_transport_interface.h"
#undef NDEBUG
#include <assert.h>

static unsigned compat_guest_fs_test_queries, compat_guest_fs_test_clients;
static LONG compat_guest_fs_test_status;

static NTSTATUS NTAPI compat_guest_fs_test_query(HANDLE dir, HANDLE event, PIO_APC_ROUTINE apc,
    PVOID context, PIO_STATUS_BLOCK io, PVOID data, ULONG size, FILE_INFORMATION_CLASS type,
    BOOLEAN single, PUNICODE_STRING filter, BOOLEAN restart)
{
    FILE_BOTH_DIR_INFORMATION *rows = data;
    unsigned page = compat_guest_fs_test_queries++;
    assert(dir == (HANDLE)&compat_guest_fs_test_queries && !event && !apc && !context);
    assert(type == FileBothDirectoryInformation && !filter && !single && restart == !page);
    assert(size == 2 * sizeof(*rows));
    if (page >= 2) return STATUS_NO_MORE_FILES;
    /* First page matches only name or index. The next page starts with a length mismatch. */
    rows[0].FileIndex = page ? 7 : 6;
    rows[0].FileNameLength = page ? 0 : sizeof(WCHAR);
    rows[0].FileName[0] = L'A';
    rows[0].NextEntryOffset = sizeof(*rows);
    rows[1].FileIndex = 7;
    rows[1].FileNameLength = sizeof(WCHAR);
    rows[1].FileName[0] = page ? L'A' : L'B';
    rows[1].NextEntryOffset = 0;
    io->Information = size;
    return STATUS_SUCCESS;
}

LONG compat_base_client(const compat_base_transport **client)
{
    ++compat_guest_fs_test_clients;
    *client = NULL;
    return compat_guest_fs_test_status;
}

static ULONG NTAPI compat_guest_fs_test_error(NTSTATUS status)
{
    assert(status == STATUS_ACCESS_DENIED);
    return ERROR_ACCESS_DENIED;
}

#define NtQueryDirectoryFile compat_guest_fs_test_query
#define RtlNtStatusToDosError compat_guest_fs_test_error
#include "compat/guest-fs/guest_file_nt.c"
#include "compat/guest-fs/guest_drive.c"

static void compat_guest_fs_test_resume(void)
{
    FILE_BOTH_DIR_INFORMATION rows[2] = {0};
    DEM_RESTART_HINT hint;
    PVOID match;
    HANDLE dir = (HANDLE)&compat_guest_fs_test_queries;
    rows[0].FileNameLength = sizeof(hint.Name) + sizeof(WCHAR);
    DemCaptureRestartHint(&hint, rows);
    assert(!hint.Length);
    rows[0].FileIndex = 7;
    rows[0].FileNameLength = sizeof(WCHAR);
    rows[0].FileName[0] = L'A';
    DemCaptureRestartHint(&hint, rows);
    assert(DemFindRestartHint(&hint, dir, rows, sizeof(rows), &match) == STATUS_SUCCESS);
    assert(match == rows + 1 && compat_guest_fs_test_queries == 2);
    compat_guest_fs_test_queries = 0;
    hint.Index = 8;
    assert(DemFindRestartHint(&hint, dir, rows, sizeof(rows), &match) == STATUS_NO_MORE_FILES);
    assert(!match && compat_guest_fs_test_queries == 3);
}

int main(void)
{
    char block[] = "C:\\DOS\0";
    compat_guest_fs_test_resume();
    assert(!SetVDMCurrentDirectories(sizeof(block) - 1, block) && GetLastError() == ERROR_INVALID_PARAMETER);
    assert(!compat_guest_fs_test_clients);
    /* A bound client cannot publish exit directories through this transport. */
    assert(!SetVDMCurrentDirectories(sizeof(block), block) && GetLastError() == ERROR_INVALID_PARAMETER);
    assert(compat_guest_fs_test_clients == 1);
    compat_guest_fs_test_status = STATUS_ACCESS_DENIED;
    assert(!SetVDMCurrentDirectories(sizeof(block), block) && GetLastError() == ERROR_ACCESS_DENIED);
    assert(compat_guest_fs_test_clients == 2);
    return 0;
}
