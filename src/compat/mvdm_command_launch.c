#include "include/mvdm_command_text.h"
#include "include/mvdm_command_launch.h"
#include "include/mvdm_command_native_child.h"
#include "include/command_services.h"
#include "include/guest_fs.h"
#include "include/guest_application.h"

#include <string.h>
#include <wchar.h>

/* OpenNT public/sdk/inc/ntrtl.h, native counted-string conversion ABI. */
NTSTATUS NTAPI RtlOemStringToUnicodeString(PUNICODE_STRING, PCOEM_STRING, BOOLEAN);

/* The selected original COMMAND environment algorithm. It builds a private,
 * sorted ANSI block and retains host COMSPEC rather than guest COMMAND.COM. */
/* The existing immutable COMMAND service table carries its C provider. */

static DWORD ansi_copy(const char *source, ANSI_STRING *output)
{
    OEM_STRING oem;
    UNICODE_STRING unicode = {0};
    NTSTATUS status;
    size_t length = strlen(source);
    if (length >= UINT16_MAX) return ERROR_FILENAME_EXCED_RANGE;
    oem.Buffer = (PCHAR)source;
    oem.Length = (USHORT)length;
    oem.MaximumLength = (USHORT)(length + 1);
    status = RtlOemStringToUnicodeString(&unicode, &oem, TRUE);
    if (NT_SUCCESS(status)) {
        status = RtlUnicodeStringToAnsiString(output, &unicode, TRUE);
        RtlFreeUnicodeString(&unicode);
    }
    return NT_SUCCESS(status) ? ERROR_SUCCESS :
        compat_command_current_services()->status_to_dos_error(status);
}

/* Extracted from OpenNT base/mvdm/dos/command/cmdexec.c, cmdCreateProcess.
 * Keep conversion before the original environment algorithm and its error
 * result. Allocated command storage avoids modifying either caller's capture. */
DWORD ntvdm_command_prepare_text(const char *command, const char *environment,
    PANSI_STRING command_out, PANSI_STRING environment_out)
{
    DWORD error;
    if (!command_out || !environment_out || command_out == environment_out)
        return ERROR_INVALID_PARAMETER;
    ZeroMemory(command_out, sizeof(*command_out));
    ZeroMemory(environment_out, sizeof(*environment_out));
    if (!command) return ERROR_INVALID_PARAMETER;
    error = ansi_copy(command, command_out);
    if (!error && environment &&
        !compat_command_current_services()->transform_environment(
            (PCHAR)environment, environment_out))
        error = ERROR_NOT_ENOUGH_MEMORY;
    if (error) {
        RtlFreeAnsiString(environment_out);
        RtlFreeAnsiString(command_out);
        ZeroMemory(command_out, sizeof(*command_out));
        ZeroMemory(environment_out, sizeof(*environment_out));
    }
    return error;
}

/* Retain the existing ANSI launch ABI, but never launch a different pathname
 * after best-fit/default-character conversion. The RTL still owns allocation. */
static DWORD mapped_name_to_ansi(PCUNICODE_STRING input, PANSI_STRING output)
{
    NTSTATUS status = RtlUnicodeStringToAnsiString(output, input, TRUE);
    PWSTR roundtrip;
    DWORD error = ERROR_SUCCESS;
    int length;
    if (!NT_SUCCESS(status))
        return compat_command_current_services()->status_to_dos_error(status);
    roundtrip = HeapAlloc(GetProcessHeap(), 0, input->Length + sizeof(WCHAR));
    if (!roundtrip) error = ERROR_NOT_ENOUGH_MEMORY;
    else {
        length = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, output->Buffer,
            output->Length, roundtrip, input->Length / sizeof(WCHAR) + 1);
        if (!length || length * sizeof(WCHAR) != input->Length ||
            memcmp(roundtrip, input->Buffer, input->Length))
            error = ERROR_NO_UNICODE_TRANSLATION;
        HeapFree(GetProcessHeap(), 0, roundtrip);
    }
    if (error) {
        RtlFreeAnsiString(output);
        ZeroMemory(output, sizeof(*output));
    }
    return error;
}

DWORD ntvdm_command_prepare_directory(const char *input, ANSI_STRING *output, ANSI_STRING *caller)
{
    compat_guest_drives *context = NULL;
    OEM_STRING oem;
    UNICODE_STRING unicode = {0}, resolved;
    PWSTR guest = NULL, host = NULL;
    DWORD error = compat_guest_fs_select_context(&context), attributes;
    NTSTATUS status;
    size_t length;
    if (error) return error;
    if (!compat_guest_drives_mask(context)) return input ? ansi_copy(input, output) : ERROR_SUCCESS;
    if (!input) input = ".";
    length = strlen(input);
    if (length >= UINT16_MAX) return ERROR_FILENAME_EXCED_RANGE;
    oem.Buffer = (PCHAR)input; oem.Length = (USHORT)length;
    oem.MaximumLength = (USHORT)(length + 1);
    status = RtlOemStringToUnicodeString(&unicode, &oem, TRUE);
    if (!NT_SUCCESS(status))
        return compat_command_current_services()->status_to_dos_error(status);
    /* Synchronous CPU admission selects the VM once. Capture both names
     * together. Several DOS directories can denote the same host path. */
    error = compat_guest_drives_resolve(context, unicode.Buffer, &guest, &host);
    if (error) goto done;
    attributes = GetFileAttributesW(host);
    if (attributes == INVALID_FILE_ATTRIBUTES) { error = GetLastError(); goto done; }
    if (!(attributes & FILE_ATTRIBUTE_DIRECTORY)) { error = ERROR_DIRECTORY; goto done; }
    length = wcslen(host) * sizeof(WCHAR);
    if (length > UINT16_MAX - sizeof(WCHAR)) { error = ERROR_FILENAME_EXCED_RANGE; goto done; }
    resolved.Buffer = host; resolved.Length = (USHORT)length;
    resolved.MaximumLength = (USHORT)(length + sizeof(WCHAR));
    error = mapped_name_to_ansi(&resolved, output);
    if (!error && caller && _wcsicmp(guest, host)) {
        RtlInitUnicodeString(&resolved, guest);
        error = mapped_name_to_ansi(&resolved, caller);
        if (error) {
            RtlFreeAnsiString(output);
            ZeroMemory(output, sizeof(*output));
        }
    }
done:
    compat_guest_drives_free(guest); compat_guest_drives_free(host);
    RtlFreeUnicodeString(&unicode);
    return error;
}

DWORD ntvdm_command_decode_oem(const char *text, PUNICODE_STRING output)
{
    OEM_STRING input;
    NTSTATUS status;
    size_t length = strlen(text);
    if (length >= UINT16_MAX) return ERROR_FILENAME_EXCED_RANGE;
    input.Buffer = (PCHAR)text;
    input.Length = (USHORT)length;
    input.MaximumLength = (USHORT)(length + 1u);
    status = RtlOemStringToUnicodeString(output, &input, TRUE);
    return NT_SUCCESS(status) ? ERROR_SUCCESS :
        compat_command_current_services()->status_to_dos_error(status);
}

DWORD ntvdm_command_decode_path(const char *environment, PUNICODE_STRING output)
{
    const char *entry;
    for (entry = environment; entry && *entry; entry += strlen(entry) + 1u)
        if (!_strnicmp(entry, "PATH=", 5))
            return ntvdm_command_decode_oem(entry + 5, output);
    return ERROR_SUCCESS;
}

DWORD ntvdm_command_prepare_image(const char *command,const char *environment,
    PANSI_STRING output)
{
    compat_guest_drives *context=NULL;
    UNICODE_STRING wide={0},path={0},resolved;
    PWSTR native=NULL;
    size_t length;
    DWORD error;
    if(!output)return ERROR_INVALID_PARAMETER;
    ZeroMemory(output,sizeof(*output));
    error=compat_guest_fs_select_context(&context);
    if(error || !compat_guest_drives_mask(context))return error;
    if(!command)return ERROR_INVALID_PARAMETER;
    error = ntvdm_command_decode_oem(command, &wide);
    if (error) goto done;
    error = ntvdm_command_decode_path(environment, &path);
    if (error) goto done;
    error=compat_guest_application_command(context,wide.Buffer,path.Buffer,&native);
    if(error)goto done;
    length=wcslen(native)*sizeof(WCHAR);
    if(length>UINT16_MAX-sizeof(WCHAR)){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    resolved.Buffer=native;resolved.Length=(USHORT)length;
    resolved.MaximumLength=(USHORT)(length+sizeof(WCHAR));
    error = mapped_name_to_ansi(&resolved, output);
done:
    compat_guest_drives_free(native);
    RtlFreeUnicodeString(&path);RtlFreeUnicodeString(&wide);
    return error;
}

DWORD ntvdm_command_launch_prepare_guest(const mvdm_command_capture_view *view,
    const HANDLE defaults[3], ntvdm_command_launch **output)
{
    ANSI_STRING command = {0}, directory = {0}, environment = {0};
    HANDLE streams[3];
    size_t bytes, i;
    DWORD error;
    if (output) *output = NULL;
    if (!view || !defaults || !output || !view->command || !view->directory ||
        !view->environment || view->environment_bytes < 2 ||
        view->service > MVDM_COMMAND_SERVICE_EXECUTE) return ERROR_INVALID_PARAMETER;
    /* Capture already bounds the source, but reject a malformed view before
     * the original transform walks its double-NUL-terminated input. */
    for (bytes = 0; bytes + 1 < view->environment_bytes; ++bytes)
        if (!view->environment[bytes] && !view->environment[bytes + 1]) break;
    if (bytes + 2 != view->environment_bytes) return ERROR_INVALID_DATA;
    error = ntvdm_command_prepare_text(view->command, view->environment,
        &command, &environment);
    if (error) goto done;
    error = ntvdm_command_prepare_directory(view->directory, &directory, NULL);
    if (error) goto done;
    if(view->service==MVDM_COMMAND_SERVICE_NONE){
        ANSI_STRING image={0};
        error=ntvdm_command_prepare_image(view->command,view->environment,&image);
        if(error)goto done;
        if(image.Buffer){RtlFreeAnsiString(&command);command=image;}
    }
    /* The original transform's Length is an allocation bound and can include
     * spare bytes after duplicate variables. Pass only the actual block. */
    for (bytes = 0; bytes + 1 < environment.Length; ++bytes)
        if (!environment.Buffer[bytes] && !environment.Buffer[bytes + 1]) break;
    if (bytes + 1 >= environment.Length) { error = ERROR_INVALID_DATA; goto done; }
    for (i = 0; i < 3; ++i)
        streams[i] = view->standard_handles[i] == UINT32_MAX ? defaults[i] :
            (HANDLE)(ULONG_PTR)view->standard_handles[i];
    /* Resolve and duplicate while the source handles are still owned by this
     * CPU admission; later executor threads never consult ambient handles. */
    error = ntvdm_command_launch_prepare(view->service, command.Buffer,
        environment.Buffer, bytes + 2, directory.Buffer, streams, output);
done:
    RtlFreeAnsiString(&environment);
    RtlFreeAnsiString(&directory);
    RtlFreeAnsiString(&command);
    return error;
}
