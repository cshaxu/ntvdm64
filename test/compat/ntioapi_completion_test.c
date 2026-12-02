#define WIN32_NO_STATUS
#include <windows.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#include <winternl.h>
#include <stdio.h>
#include <string.h>

static FARPROC completion_lookup(HMODULE module, LPCSTR name);
#define GetProcAddress completion_lookup
#include "../../src/compat/ntioapi_facade.c"
#undef GetProcAddress

static PIO_STATUS_BLOCK pending_status;
static HANDLE pending_event;
static PVOID pending_context;
static PIO_APC_ROUTINE pending_apc;
static unsigned apc_calls;
static NTSTATUS provider_result = STATUS_PENDING;
static unsigned checks, failures;

static NTSTATUS NTAPI control_pending(HANDLE file, HANDLE event,
    PIO_APC_ROUTINE apc, PVOID context, PIO_STATUS_BLOCK status, ULONG code,
    PVOID input, ULONG input_length, PVOID output, ULONG output_length)
{
    (void)file; (void)code; (void)input; (void)input_length;
    (void)output; (void)output_length;
    pending_status = status;
    pending_event = event;
    pending_context = context;
    pending_apc = apc;
    if (provider_result != STATUS_PENDING) {
        status->Status = provider_result;
        status->Information = 19;
    }
    return provider_result;
}

static NTSTATUS NTAPI directory_pending(HANDLE file, HANDLE event,
    PIO_APC_ROUTINE apc, PVOID context, PIO_STATUS_BLOCK status,
    PVOID information, ULONG length, ADAPTER_FILE_INFORMATION_CLASS kind,
    BOOLEAN one, PUNICODE_STRING name, BOOLEAN restart)
{
    (void)kind; (void)one; (void)name; (void)restart;
    return control_pending(file, event, apc, context, status, 0,
                           information, length, NULL, 0);
}

static FARPROC completion_lookup(HMODULE module, LPCSTR name)
{
    if (!strcmp(name, "NtQueryDirectoryFile")) return (FARPROC)directory_pending;
    if (!strcmp(name, "NtFsControlFile") ||
        !strcmp(name, "NtDeviceIoControlFile")) return (FARPROC)control_pending;
    return GetProcAddress(module, name);
}

static void check(BOOL condition, const char *name)
{
    ++checks;
    if (!condition) { ++failures; printf("FAIL %s\n", name); }
}

static VOID NTAPI completion_apc(PVOID context, PIO_STATUS_BLOCK status, ULONG reserved)
{
    (void)reserved;
    check(context == pending_context && status == pending_status, "APC identity");
    ++apc_calls;
}

int main(void)
{
    unsigned kind, outcome;
    HANDLE event = CreateEventW(NULL, TRUE, FALSE, NULL);
    check(event != NULL, "event created");
    for (outcome = 0; outcome != 4; ++outcome) for (kind = 0; kind != 3; ++kind) {
        OPENNT_IO_STATUS_BLOCK status = { STATUS_UNSUCCESSFUL, 0x12345678 };
        NTSTATUS result;
        provider_result = outcome < 2 ? STATUS_PENDING :
                          outcome == 2 ? STATUS_SUCCESS : STATUS_ACCESS_DENIED;
        ResetEvent(event);
        pending_status = NULL;
        if (kind == 0)
            result = opennt_NtQueryDirectoryFile(NULL, event, completion_apc, &kind,
                &status, NULL, 0, (ADAPTER_FILE_INFORMATION_CLASS)1,
                FALSE, NULL, FALSE);
        else if (kind == 1)
            result = opennt_NtFsControlFile(NULL, event, completion_apc, &kind,
                &status, 0, NULL, 0, NULL, 0);
        else
            result = opennt_NtDeviceIoControlFile(NULL, event, completion_apc, &kind,
                &status, 0, NULL, 0, NULL, 0);
        check(result == provider_result, "provider result preserved");
        check(pending_status == (PIO_STATUS_BLOCK)&status, "caller owns completion");
        check(pending_event == event && pending_context == &kind &&
              pending_apc == completion_apc, "completion routing");
        if (outcome >= 2) {
            check(status.Status == provider_result && status.Information == 19,
                  "synchronous completion");
            continue;
        }
        check(status.Status == STATUS_UNSUCCESSFUL && status.Information == 0x12345678,
              "pending call does not fabricate completion");
        if (pending_status == (PIO_STATUS_BLOCK)&status) {
            pending_status->Information = 37;
            pending_status->Status = outcome == 0 ? STATUS_SUCCESS : STATUS_CANCELLED;
            pending_apc(pending_context, pending_status, 0);
            SetEvent(pending_event);
            check(WaitForSingleObject(event, 0) == WAIT_OBJECT_0, "completion event");
            check(status.Status == (outcome == 0 ? STATUS_SUCCESS : STATUS_CANCELLED) && status.Information == 37,
                  "completion after facade returns");
        }
    }
    CloseHandle(event);
    check(apc_calls == 6, "all pending requests completed or cancelled before release");
    printf("ntioapi completion: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}
