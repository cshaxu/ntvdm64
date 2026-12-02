#define WIN32_NO_STATUS
#include <windows.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#include <winternl.h>
#include <devioctl.h>
#include "compat/include/ntioapi.h"

#undef IO_STATUS_BLOCK
#undef PIO_STATUS_BLOCK

typedef NTSTATUS (NTAPI *PFN_NT_QUERY_DIRECTORY_FILE)(
    HANDLE, HANDLE, PIO_APC_ROUTINE, PVOID, PIO_STATUS_BLOCK, PVOID, ULONG,
    ADAPTER_FILE_INFORMATION_CLASS, BOOLEAN, PUNICODE_STRING, BOOLEAN);
typedef NTSTATUS (NTAPI *PFN_NT_QUERY_VOLUME_INFORMATION_FILE)(
    HANDLE, PIO_STATUS_BLOCK, PVOID, ULONG, ADAPTER_FS_INFORMATION_CLASS);
typedef NTSTATUS (NTAPI *PFN_NT_OPEN_SYMBOLIC_LINK_OBJECT)(
    PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES);
typedef NTSTATUS (NTAPI *PFN_NT_QUERY_SYMBOLIC_LINK_OBJECT)(
    HANDLE, PUNICODE_STRING, PULONG);
typedef NTSTATUS (NTAPI *PFN_NT_OPEN_FILE)(
    PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PIO_STATUS_BLOCK, ULONG, ULONG);
typedef NTSTATUS (NTAPI *PFN_NT_CREATE_FILE)(
    PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PIO_STATUS_BLOCK, PLARGE_INTEGER,
    ULONG, ULONG, ULONG, ULONG, PVOID, ULONG);
typedef NTSTATUS (NTAPI *PFN_NT_QUERY_OBJECT)(
    HANDLE, ULONG, PVOID, ULONG, PULONG);
typedef NTSTATUS (NTAPI *PFN_NT_QUERY_INFORMATION_FILE)(
    HANDLE, PIO_STATUS_BLOCK, PVOID, ULONG, ULONG);
typedef NTSTATUS (NTAPI *PFN_NT_FS_CONTROL_FILE)(
    HANDLE, HANDLE, PIO_APC_ROUTINE, PVOID, PIO_STATUS_BLOCK, ULONG,
    PVOID, ULONG, PVOID, ULONG);
typedef NTSTATUS (NTAPI *PFN_NT_DEVICE_IO_CONTROL_FILE)(
    HANDLE, HANDLE, PIO_APC_ROUTINE, PVOID, PIO_STATUS_BLOCK, ULONG,
    PVOID, ULONG, PVOID, ULONG);

static FARPROC ntioapi_lookup(const char *name)
{
    HMODULE module = GetModuleHandleW(L"ntdll.dll");
    return module == NULL ? NULL : GetProcAddress(module, name);
}

/* This original-ABI facade is built only into the x86 worker. Completion may
 * outlive the call, so the native provider must retain the caller's record. */
C_ASSERT(sizeof(OPENNT_IO_STATUS_BLOCK)==sizeof(IO_STATUS_BLOCK));
C_ASSERT(offsetof(OPENNT_IO_STATUS_BLOCK,Status)==offsetof(IO_STATUS_BLOCK,Status));
C_ASSERT(offsetof(OPENNT_IO_STATUS_BLOCK,Information)==offsetof(IO_STATUS_BLOCK,Information));
NTSTATUS NTAPI opennt_NtQueryDirectoryFile(
    HANDLE file, HANDLE event, PIO_APC_ROUTINE apc, PVOID context,
    POPENNT_IO_STATUS_BLOCK status, PVOID information, ULONG length,
    ADAPTER_FILE_INFORMATION_CLASS information_class, BOOLEAN one_entry,
    PUNICODE_STRING name, BOOLEAN restart)
{
    PFN_NT_QUERY_DIRECTORY_FILE entry =
        (PFN_NT_QUERY_DIRECTORY_FILE)ntioapi_lookup("NtQueryDirectoryFile");
    if (entry == NULL) return STATUS_NOT_IMPLEMENTED;
    return entry(file, event, apc, context, (PIO_STATUS_BLOCK)status, information, length,
                   information_class, one_entry, name, restart);
}

NTSTATUS NTAPI opennt_NtQueryVolumeInformationFile(
    HANDLE file, POPENNT_IO_STATUS_BLOCK status, PVOID information, ULONG length,
    ADAPTER_FS_INFORMATION_CLASS information_class)
{
    PFN_NT_QUERY_VOLUME_INFORMATION_FILE entry =
        (PFN_NT_QUERY_VOLUME_INFORMATION_FILE)ntioapi_lookup("NtQueryVolumeInformationFile");
    if (entry == NULL) return STATUS_NOT_IMPLEMENTED;
    return entry(file, (PIO_STATUS_BLOCK)status, information, length, information_class);
}

NTSTATUS NTAPI opennt_NtOpenSymbolicLinkObject(
    PHANDLE link, ACCESS_MASK access, POBJECT_ATTRIBUTES attributes)
{
    PFN_NT_OPEN_SYMBOLIC_LINK_OBJECT entry =
        (PFN_NT_OPEN_SYMBOLIC_LINK_OBJECT)ntioapi_lookup("NtOpenSymbolicLinkObject");
    return entry == NULL ? STATUS_NOT_IMPLEMENTED : entry(link, access, attributes);
}

NTSTATUS NTAPI opennt_NtQuerySymbolicLinkObject(
    HANDLE link, PUNICODE_STRING target, PULONG returned_length)
{
    PFN_NT_QUERY_SYMBOLIC_LINK_OBJECT entry =
        (PFN_NT_QUERY_SYMBOLIC_LINK_OBJECT)ntioapi_lookup("NtQuerySymbolicLinkObject");
    return entry == NULL ? STATUS_NOT_IMPLEMENTED :
        entry(link, target, returned_length);
}

NTSTATUS NTAPI opennt_NtOpenFile(
    PHANDLE file, ACCESS_MASK access, POBJECT_ATTRIBUTES attributes,
    POPENNT_IO_STATUS_BLOCK status, ULONG share, ULONG options)
{
    PFN_NT_OPEN_FILE entry = (PFN_NT_OPEN_FILE)ntioapi_lookup("NtOpenFile");
    if (entry == NULL) return STATUS_NOT_IMPLEMENTED;
    return entry(file, access, attributes, (PIO_STATUS_BLOCK)status, share, options);
}

NTSTATUS NTAPI opennt_NtCreateFile(
    PHANDLE file, ACCESS_MASK access, POBJECT_ATTRIBUTES attributes,
    POPENNT_IO_STATUS_BLOCK status, PLARGE_INTEGER allocation_size,
    ULONG attributes_flags, ULONG share, ULONG disposition, ULONG options,
    PVOID ea_buffer, ULONG ea_length)
{
    PFN_NT_CREATE_FILE entry =
        (PFN_NT_CREATE_FILE)ntioapi_lookup("NtCreateFile");
    if (entry == NULL) return STATUS_NOT_IMPLEMENTED;
    return entry(file, access, attributes, (PIO_STATUS_BLOCK)status, allocation_size,
                   attributes_flags, share, disposition, options, ea_buffer,
                   ea_length);
}

NTSTATUS NTAPI opennt_NtQueryObject(
    HANDLE handle, ULONG information_class, PVOID information,
    ULONG information_length, PULONG return_length)
{
    PFN_NT_QUERY_OBJECT entry =
        (PFN_NT_QUERY_OBJECT)ntioapi_lookup("NtQueryObject");
    return entry == NULL ? STATUS_NOT_IMPLEMENTED :
        entry(handle, information_class, information, information_length,
              return_length);
}

NTSTATUS NTAPI opennt_NtQueryInformationFile(
    HANDLE file, POPENNT_IO_STATUS_BLOCK status, PVOID information,
    ULONG length, ADAPTER_FILE_INFORMATION_CLASS information_class)
{
    PFN_NT_QUERY_INFORMATION_FILE entry =
        (PFN_NT_QUERY_INFORMATION_FILE)ntioapi_lookup("NtQueryInformationFile");
    if (entry == NULL) return STATUS_NOT_IMPLEMENTED;
    return entry(file, (PIO_STATUS_BLOCK)status, information, length, (ULONG)information_class);
}

NTSTATUS NTAPI opennt_NtFsControlFile(
    HANDLE file, HANDLE event, PIO_APC_ROUTINE apc, PVOID context,
    POPENNT_IO_STATUS_BLOCK status, ULONG code, PVOID input, ULONG input_length,
    PVOID output, ULONG output_length)
{
    PFN_NT_FS_CONTROL_FILE entry =
        (PFN_NT_FS_CONTROL_FILE)ntioapi_lookup("NtFsControlFile");
    if (entry == NULL) return STATUS_NOT_IMPLEMENTED;
    return entry(file, event, apc, context, (PIO_STATUS_BLOCK)status, code, input,
                   input_length, output, output_length);
}

NTSTATUS NTAPI opennt_NtDeviceIoControlFile(
    HANDLE file, HANDLE event, PIO_APC_ROUTINE apc, PVOID context,
    POPENNT_IO_STATUS_BLOCK status, ULONG code, PVOID input, ULONG input_length,
    PVOID output, ULONG output_length)
{
    PFN_NT_DEVICE_IO_CONTROL_FILE entry =
        (PFN_NT_DEVICE_IO_CONTROL_FILE)ntioapi_lookup("NtDeviceIoControlFile");
    if (entry == NULL) return STATUS_NOT_IMPLEMENTED;
    return entry(file, event, apc, context, (PIO_STATUS_BLOCK)status, code, input,
                   input_length, output, output_length);
}
