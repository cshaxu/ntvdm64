#include "include/mvdm_command_native_child.h"
#include "include/guest_application.h"
#include "lib-win32/process-image/application.h"
#include "lib-win32/process-image/application_search.h"
#include "include/command_services.h"
#include "include/mvdm_command_text.h"
#include "include/guest_fs.h"

#pragma comment(lib, "shell32.lib")

#include <string.h>

#include "compat/include/guest_location.h"
#include "include/host_context.h"


#define MVDM_COMMAND_GUEST_TAIL_BYTES 124u
#define MVDM_COMMAND_NATIVE_CHILD_ENVIRONMENT_BYTES (32u * 1024u)
#define MVDM_COMMAND_NATIVE_CHILD_STANDARD_BYTES 12u

/* Extracted from OpenNT base/mvdm/dos/command/cmdexec.c, cmdExec and
 * cmdExecComspec32. Shared by live-CPU and saved-VMM-frame admission. The
 * caller owns this buffer; neither the environment nor guest state is changed.
 * Count the terminating NUL as well as the original four-byte " /c " suffix. */
DWORD mvdm_command_prepare_comspec(char command[MAX_PATH], const char *tail)
{
    DWORD length = GetEnvironmentVariableA("COMSPEC", command, MAX_PATH);
    if (!length || length >= MAX_PATH) return ERROR_BAD_ENVIRONMENT;
    if (tail) {
        size_t bytes = strlen(tail);
        if (bytes >= MAX_PATH || length + 4u + bytes >= MAX_PATH)
            return ERROR_BAD_ENVIRONMENT;
        memcpy(command + length, " /c ", 4);
        memcpy(command + length + 4, tail, bytes + 1);
    }
    return ERROR_SUCCESS;
}

typedef struct mvdm_command_native_child_state {
    compat_host_context *owner;
    uint32_t owner_epoch;
    uint32_t active;
    uint32_t command_service;
    uint32_t command_bytes;
    uint32_t environment_bytes;
    uint8_t default_drive;
    ULONG standard_handles[3];
    char command[MAX_PATH];
    char command_service_tail[MVDM_COMMAND_GUEST_TAIL_BYTES];
    char environment[MVDM_COMMAND_NATIVE_CHILD_ENVIRONMENT_BYTES];
    char directory[MAX_PATH];
    ANSI_STRING host_directory, guest_directory;
    ANSI_STRING host_command;
} mvdm_command_native_child_state;

static int state_current(mvdm_command_native_child_state **state_out)
{
    compat_host_context *owner = compat_host_context_current();
    mvdm_command_native_child_state *state;

    if (state_out != NULL) *state_out = NULL;
    if (owner == NULL || !compat_host_context_valid(owner) ||
        owner->state != COMPAT_HOST_CONTEXT_ACTIVE) return 0;
    state = (mvdm_command_native_child_state *)owner->mvdm_command_native_child;
    if (state == NULL || state->owner != owner || state->owner_epoch != owner->epoch)
        return 0;
    if (state_out != NULL) *state_out = state;
    return 1;
}

static void state_teardown(void *context)
{
    mvdm_command_native_child_state *state =
        (mvdm_command_native_child_state *)context;
    if (state == NULL) return;
    if (state->owner != NULL && state->owner->mvdm_command_native_child == state)
        state->owner->mvdm_command_native_child = NULL;
    RtlFreeAnsiString(&state->host_command);
    RtlFreeAnsiString(&state->host_directory);
    RtlFreeAnsiString(&state->guest_directory);
    SecureZeroMemory(state, sizeof(*state));
    HeapFree(GetProcessHeap(), 0u, state);
}

static int state_ensure(mvdm_command_native_child_state **state_out)
{
    compat_host_context *owner = compat_host_context_current();
    mvdm_command_native_child_state *state;

    if (state_out != NULL) *state_out = NULL;
    if (owner == NULL || !compat_host_context_valid(owner) ||
        owner->state != COMPAT_HOST_CONTEXT_ACTIVE) return 0;
    state = (mvdm_command_native_child_state *)owner->mvdm_command_native_child;
    if (state != NULL) {
        if (state->owner != owner || state->owner_epoch != owner->epoch) return 0;
        if (state_out != NULL) *state_out = state;
        return 1;
    }
    state = (mvdm_command_native_child_state *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY,
        sizeof(*state));
    if (state == NULL) return 0;
    state->owner = owner;
    state->owner_epoch = owner->epoch;
    owner->mvdm_command_native_child = state;
    if (!compat_host_context_register(owner, state_teardown, state)) {
        owner->mvdm_command_native_child = NULL;
        SecureZeroMemory(state, sizeof(*state));
        HeapFree(GetProcessHeap(), 0u, state);
        return 0;
    }
    if (state_out != NULL) *state_out = state;
    return 1;
}

static DWORD copy_guest_command(const mvdm_guest_location *location, uint32_t base,
    char destination[MAX_PATH], uint32_t *bytes_out, BOOL terminate_guest)
{
    mvdm_guest_location probe;
    mvdm_guest_location_lease lease;
    uint32_t index;

    if (bytes_out != NULL) *bytes_out = 0u;
    if (location == NULL || bytes_out == NULL) return ERROR_INVALID_ADDRESS;
    probe = *location;
    for (index = 0u; index < MVDM_COMMAND_GUEST_TAIL_BYTES; ++index) {
        if (!compat_command_current_services()->acquire_vm(&probe, base, 1u,
                terminate_guest ? GUEST_MEMORY_ACCESS_WRITE : GUEST_MEMORY_ACCESS_READ,
                &lease)) return ERROR_INVALID_ADDRESS;
        destination[index] = (char)lease.bytes[0];
        if (lease.bytes[0] == 0x0du) {
            /* Original cmdExec changes the CR terminator in place before it
             * starts cmdExec32.  Preserve that observable guest write while
             * keeping the copied worker input self-contained. */
            if (terminate_guest) lease.bytes[0] = 0u;
            if (!compat_command_current_services()->release_location(&lease, terminate_guest))
                return ERROR_INVALID_ADDRESS;
            destination[index] = '\0';
            *bytes_out = index + 1u;
            return ERROR_SUCCESS;
        }
        if (!compat_command_current_services()->release_location(&lease, 0)) return ERROR_INVALID_ADDRESS;
        if (probe.offset == UINT16_MAX) return ERROR_INVALID_ADDRESS;
        ++probe.offset;
    }
    return ERROR_BAD_FORMAT;
}

static int copy_guest_environment(const mvdm_guest_location *location, uint32_t base,
    char destination[MVDM_COMMAND_NATIVE_CHILD_ENVIRONMENT_BYTES], uint32_t *bytes_out)
{
    mvdm_guest_location probe;
    mvdm_guest_location_lease lease;
    uint32_t index;
    uint32_t zero_run = 0u;

    if (bytes_out != NULL) *bytes_out = 0u;
    if (location == NULL || bytes_out == NULL) return 0;
    probe = *location;
    for (index = 0u; index < MVDM_COMMAND_NATIVE_CHILD_ENVIRONMENT_BYTES; ++index) {
        if (!compat_command_current_services()->acquire_vm(&probe, base, 1u,
                GUEST_MEMORY_ACCESS_READ, &lease)) return 0;
        destination[index] = (char)lease.bytes[0];
        if (!compat_command_current_services()->release_location(&lease, 0)) return 0;
        if (destination[index] == '\0') {
            if (++zero_run == 2u) {
                *bytes_out = index + 1u;
                return 1;
            }
        } else {
            zero_run = 0u;
        }
        if (probe.offset == UINT16_MAX) return 0;
        ++probe.offset;
    }
    return 0;
}

typedef struct guest_application_scope {
    compat_guest_drives *drives;
    PCWSTR path;
} guest_application_scope;

static DWORD resolve_guest_application(void *context, PCWSTR image, PWSTR path, DWORD capacity)
{
    const guest_application_scope *scope = context;
    if (scope->drives)
        return compat_guest_application_resolve(scope->drives, image, scope->path, path, capacity);
    return win32_resolve_application_with_path(image, scope->path, path, capacity);
}

/* Inspect the same tail and PATH that COMMAND supplied, without modifying
 * guest bytes or setting up a native child request. */
BOOL mvdm_command_native_child_is_dos(uint16_t segment, uint16_t offset,
    uint16_t environment_segment)
{
    DWORD saved_error = GetLastError();
    uint32_t bytes;
    mvdm_guest_location location;
    guest_application_scope scope = {0};
    char command[MAX_PATH];
    char *environment = NULL;
    UNICODE_STRING wide = {0}, paths = {0};
    WCHAR path[MAX_PATH], normalized[MAX_PATH + 8];
    win32_application target = {0};
    BOOL dos = FALSE;

    if (compat_guest_fs_select_context(&scope.drives) ||
        !mvdm_guest_location_set_real_mode(&location, segment, offset) ||
        copy_guest_command(&location, 0, command, &bytes, FALSE) ||
        ntvdm_command_decode_oem(command, &wide) ||
        !mvdm_guest_location_set_real_mode(&location, environment_segment, 0))
        goto done;
    environment = HeapAlloc(GetProcessHeap(), 0, MVDM_COMMAND_NATIVE_CHILD_ENVIRONMENT_BYTES);
    if (!environment || !copy_guest_environment(&location, 0, environment, &bytes)) goto done;
    if (ntvdm_command_decode_path(environment, &paths)) goto done;
    scope.path = paths.Buffer;
    if (!win32_application_identify(wide.Buffer, resolve_guest_application, &scope,
            path, ARRAYSIZE(path), normalized, ARRAYSIZE(normalized), &target))
        dos = target.classified && (target.type == SCS_DOS_BINARY || target.type == SCS_PIF_BINARY);
done:
    win32_application_release(&target);
    RtlFreeUnicodeString(&paths);
    RtlFreeUnicodeString(&wide);
    if (environment) HeapFree(GetProcessHeap(), 0, environment);
    SetLastError(saved_error);
    return dos;
}

static int copy_standard_handles(const mvdm_guest_location *location, uint32_t base,
    ULONG handles_out[3])
{
    mvdm_guest_location_lease lease;
    uint32_t index;

    if (location == NULL || handles_out == NULL ||
        !compat_command_current_services()->acquire_vm(location, base,
            MVDM_COMMAND_NATIVE_CHILD_STANDARD_BYTES,
            GUEST_MEMORY_ACCESS_READ, &lease)) return 0;
    for (index = 0u; index < 3u; ++index) {
        uint32_t offset = index * 4u;
        handles_out[index] = (ULONG)((uint32_t)lease.bytes[offset] |
            ((uint32_t)lease.bytes[offset + 1u] << 8u) |
            ((uint32_t)lease.bytes[offset + 2u] << 16u) |
            ((uint32_t)lease.bytes[offset + 3u] << 24u));
    }
    return compat_command_current_services()->release_location(&lease, 0);
}

static int capture_locations(mvdm_command_native_child_state *state,
    const char *host_command, const mvdm_guest_location *command_location,
    const mvdm_guest_location *environment_location,
    const mvdm_guest_location *standard_location, uint32_t base)
{
    size_t bytes;
    DWORD error;

    SetLastError(ERROR_INVALID_ADDRESS);

    if (state == NULL || environment_location == NULL ||
        standard_location == NULL || state->active != 0u) return 0;
    SecureZeroMemory(state->command, sizeof(state->command));
    SecureZeroMemory(state->environment, sizeof(state->environment));
    SecureZeroMemory(state->standard_handles, sizeof(state->standard_handles));
    if (host_command != NULL) {
        for (bytes = 0u; bytes < sizeof(state->command) &&
                host_command[bytes] != '\0'; ++bytes) {
        }
        if (bytes == sizeof(state->command)) {
            SetLastError(ERROR_BAD_FORMAT);
            return 0;
        }
        memcpy(state->command, host_command, bytes + 1u);
        state->command_bytes = (uint32_t)bytes + 1u;
    } else {
        error = copy_guest_command(command_location, base, state->command,
            &state->command_bytes, TRUE);
        if (error) {
            SetLastError(error);
            return 0;
        }
    }
    if (!copy_guest_environment(environment_location, base, state->environment,
            &state->environment_bytes) || !copy_standard_handles(standard_location, base,
            state->standard_handles)) {
        SecureZeroMemory(state->command, sizeof(state->command));
        SecureZeroMemory(state->environment, sizeof(state->environment));
        SecureZeroMemory(state->standard_handles, sizeof(state->standard_handles));
        state->command_bytes = state->environment_bytes = 0u;
        SetLastError(ERROR_INVALID_ADDRESS);
        return 0;
    }
    /* Capture on the guest thread, before cmdExec32 starts its detached
     * CreateProcess worker and re-enters GetNextVDMCommand. */
    state->active = 1u;


    return 1;
}

/* cmdCreateProcess runs off the CPU thread. Snapshot the VM's ANSI drive
 * override while its NIDDB slot is selected. Mapped host paths take priority. */
static int capture_directory(mvdm_command_native_child_state *state, uint8_t drive)
{
    DWORD error = ntvdm_command_prepare_directory(NULL, &state->host_directory,
        &state->guest_directory);
    state->directory[0] = 0;
    if (!error && !state->host_directory.Buffer) {
        const char *path = compat_guest_fs_drive_override(drive);
        if (path) {
            size_t length = strlen(path);
            if (length >= sizeof(state->directory)) error = ERROR_FILENAME_EXCED_RANGE;
            else memcpy(state->directory, path, length + 1);
        }
    }
    if (!error) return 1;
    mvdm_command_native_child_finish();
    SetLastError(error);
    return 0;
}

int mvdm_command_native_child_capture_guest(uint16_t command_segment,
    uint16_t command_offset, uint16_t environment_segment,
    uint16_t environment_offset, uint16_t standard_segment,
    uint16_t standard_offset, uint8_t drive)
{
    mvdm_command_native_child_state *state;
    mvdm_guest_location command;
    mvdm_guest_location environment;
    mvdm_guest_location standard;

    SetLastError(ERROR_INVALID_ADDRESS);
    if (!state_ensure(&state) ||
        !mvdm_guest_location_set_real_mode(&command, command_segment, command_offset) ||
        !mvdm_guest_location_set_real_mode(&environment, environment_segment,
            environment_offset) || !mvdm_guest_location_set_real_mode(&standard,
            standard_segment, standard_offset) || !capture_locations(state, NULL,
            &command, &environment, &standard, 0)) return 0;

    return capture_directory(state, drive);
}

int mvdm_command_native_child_capture_host_command(const char *command,
    uint16_t environment_segment, uint16_t environment_offset,
    uint16_t standard_segment, uint16_t standard_offset, uint8_t drive)
{
    mvdm_command_native_child_state *state;
    mvdm_guest_location environment;
    mvdm_guest_location standard;

    if (!(command != NULL && state_ensure(&state) &&
        mvdm_guest_location_set_real_mode(&environment, environment_segment,
            environment_offset) &&
        mvdm_guest_location_set_real_mode(&standard, standard_segment,
            standard_offset) &&
        capture_locations(state, command, NULL, &environment, &standard, 0))) return 0;
    return capture_directory(state, drive);
}

int mvdm_command_native_child_prepare_launch(void)
{
    mvdm_command_native_child_state *state;
    DWORD error;
    if(!state_current(&state) || state->active!=1u){SetLastError(ERROR_INVALID_STATE);return 0;}
    if(state->command_service!=MVDM_COMMAND_SERVICE_NONE)return 1;
    RtlFreeAnsiString(&state->host_command);
    ZeroMemory(&state->host_command,sizeof(state->host_command));
    error=ntvdm_command_prepare_image(state->command,state->environment,&state->host_command);
    if(error){SetLastError(error);return 0;}
    return 1;
}

char *mvdm_command_native_child_host_command(void)
{
    mvdm_command_native_child_state *state;
    return state_current(&state) && state->active==1u ? state->host_command.Buffer : NULL;
}

const char *mvdm_command_native_child_guest_directory(void)
{
    mvdm_command_native_child_state *state;
    return state_current(&state) && state->active==1u ? state->guest_directory.Buffer : NULL;
}

const char *mvdm_command_native_child_directory(void)
{
    mvdm_command_native_child_state *state;
    if (!state_current(&state) || state->active!=1u) return NULL;
    if (state->host_directory.Buffer) return state->host_directory.Buffer;
    return state->directory[0] ? state->directory : NULL;
}

const ULONG *mvdm_command_native_child_std_handles(void)
{
    mvdm_command_native_child_state *state;
    return state_current(&state) && state->active == 1u ? state->standard_handles : NULL;
}

const char *mvdm_command_native_child_command(void)
{
    mvdm_command_native_child_state *state;
    return state_current(&state) && state->active == 1u ? state->command : NULL;
}

const char *mvdm_command_native_child_environment(void)
{
    mvdm_command_native_child_state *state;
    return state_current(&state) && state->active == 1u ? state->environment : NULL;
}

int mvdm_command_native_child_replace_command(const char *command)
{
    mvdm_command_native_child_state *state;
    size_t bytes;

    if (command == NULL || !state_current(&state) || state->active != 1u)
        return 0;
    for (bytes = 0u; bytes < sizeof(state->command) && command[bytes] != '\0';
            ++bytes) {
    }
    if (bytes == sizeof(state->command)) return 0;
    SecureZeroMemory(state->command, sizeof(state->command));
    memcpy(state->command, command, bytes + 1u);
    state->command_bytes = (uint32_t)bytes + 1u;

    return 1;
}

int mvdm_command_native_child_select_command_service(unsigned int mode)
{
    mvdm_command_native_child_state *state;
    if (!state_current(&state) || state->active != 1u ||
        (mode != MVDM_COMMAND_SERVICE_INTERACTIVE &&
         mode != MVDM_COMMAND_SERVICE_EXECUTE)) return 0;
    if (mode == MVDM_COMMAND_SERVICE_EXECUTE) {
        if (state->command_bytes == 0u ||
            state->command_bytes > sizeof(state->command_service_tail)) return 0;
        memcpy(state->command_service_tail, state->command, state->command_bytes);
    }
    state->command_service = mode;
    return 1;
}

unsigned int mvdm_command_native_child_command_service(const char **tail_out)
{
    mvdm_command_native_child_state *state;
    if (tail_out != NULL) *tail_out = NULL;
    if (!state_current(&state) || state->active != 1u) return MVDM_COMMAND_SERVICE_NONE;
    if (tail_out && state->command_service == MVDM_COMMAND_SERVICE_EXECUTE)
        *tail_out = state->command_service_tail;
    return state->command_service;
}

void mvdm_command_native_child_finish(void)
{
    mvdm_command_native_child_state *state;
    if (!state_current(&state)) return;
    RtlFreeAnsiString(&state->host_command);
    RtlFreeAnsiString(&state->host_directory);
    RtlFreeAnsiString(&state->guest_directory);
    ZeroMemory(&state->host_directory,sizeof(state->host_directory));
    ZeroMemory(&state->guest_directory,sizeof(state->guest_directory));
    ZeroMemory(&state->host_command,sizeof(state->host_command));
    SecureZeroMemory(state->command, sizeof(state->command));
    SecureZeroMemory(state->command_service_tail, sizeof(state->command_service_tail));
    SecureZeroMemory(state->environment, sizeof(state->environment));
    SecureZeroMemory(state->standard_handles, sizeof(state->standard_handles));
    state->command_bytes = state->environment_bytes = state->active = 0u;
    state->command_service = MVDM_COMMAND_SERVICE_NONE;
}

void mvdm_command_native_child_abort(void)
{
    mvdm_command_native_child_finish();
}

int mvdm_command_capture_create(const mvdm_command_capture_input *input,
    mvdm_command_capture **out)
{
    mvdm_guest_location command,environment,standard;
    mvdm_command_capture *capture;
    SetLastError(ERROR_INVALID_ADDRESS);
    if(out)*out=NULL;
    if(!input || !out || input->default_drive>=26 ||
        (input->directory && strlen(input->directory)>=MAX_PATH) ||
        input->service>MVDM_COMMAND_SERVICE_EXECUTE ||
        !mvdm_guest_location_set_real_mode(&command,input->command_segment,input->command_offset) ||
        !mvdm_guest_location_set_real_mode(&environment,input->environment_segment,input->environment_offset) ||
        !mvdm_guest_location_set_real_mode(&standard,input->standard_segment,input->standard_offset))return 0;
    capture=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*capture));
    if(!capture)return 0;
    if(!capture_locations(capture,input->host_command,&command,&environment,&standard,input->vm_linear_base)){
        DWORD error=GetLastError();
        mvdm_command_capture_destroy(capture);SetLastError(error);return 0;
    }
    capture->default_drive=input->default_drive;
    capture->command_service=input->service;
    if(input->directory)memcpy(capture->directory,input->directory,strlen(input->directory)+1);
    *out=capture;return 1;
}

int mvdm_command_capture_read(const mvdm_command_capture *capture,mvdm_command_capture_view *view)
{
    if(view)ZeroMemory(view,sizeof(*view));
    if(!capture || !view || capture->active!=1 || capture->owner)return 0;
    view->command=capture->command;view->environment=capture->environment;
    view->directory=capture->directory[0] ? capture->directory : NULL;
    view->environment_bytes=capture->environment_bytes;
    memcpy(view->standard_handles,capture->standard_handles,sizeof(view->standard_handles));
    view->default_drive=capture->default_drive;view->service=capture->command_service;
    return 1;
}

void mvdm_command_capture_destroy(mvdm_command_capture *capture)
{
    if(!capture)return;
    SecureZeroMemory(capture,sizeof(*capture));HeapFree(GetProcessHeap(),0,capture);
}
