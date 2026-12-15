/*
 * DIVERGENCE(ADAPTER-WIN32-001): NT4 supplied these interfaces from its
 * private user-mode RTL/PEB product composition.  The original MVDM support
 * sources keep their declarations and call order; this adapter implements
 * the reached subset with public Win32 APIs.  The compatibility TEB/PEB is
 * adapter-private and never exposes a real host pointer to a guest boundary.
 */
#define WIN32_NO_STATUS
#include "include/opennt_support_thread.h"
#undef WIN32_NO_STATUS
#include <ntstatus.h>

/* Opaque arguments forwarded to the original Advapi32 entry points. */
typedef CHAR *PLM_PASSWORD;
typedef struct _LM_OWF_PASSWORD *PLM_OWF_PASSWORD;
typedef struct _ENCRYPTED_LM_OWF_PASSWORD *PENCRYPTED_LM_OWF_PASSWORD;
typedef struct _CLEAR_BLOCK *PLM_SESSION_KEY;

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

typedef struct _OPENNT_SUPPORT_THREAD_STATE {
    WCHAR StaticBuffer[32767];
    OPENNT_SUPPORT_TEB Teb;
    OPENNT_SUPPORT_PROCESS_PARAMETERS Parameters;
    OPENNT_SUPPORT_PEB Peb;
    WCHAR CurrentDirectory[MAX_PATH + 2];
    WCHAR ImagePath[32767];
} OPENNT_SUPPORT_THREAD_STATE;

static __declspec(thread) OPENNT_SUPPORT_THREAD_STATE opennt_support_thread_state;
static INIT_ONCE opennt_support_lock_once = INIT_ONCE_STATIC_INIT;
static CRITICAL_SECTION opennt_support_lock;

/* The original RTL can replace Parameters.Environment itself. Release the
 * final value, not a second cached pointer, when its owning thread departs. */
static VOID NTAPI opennt_support_thread_detach(PVOID module, DWORD reason, PVOID reserved)
{
    PVOID environment;
    (void)module;
    (void)reserved;
    if (reason != DLL_THREAD_DETACH && reason != DLL_PROCESS_DETACH) return;
    environment = opennt_support_thread_state.Parameters.Environment;
    opennt_support_thread_state.Parameters.Environment = NULL;
    if (environment != NULL) (void)VirtualFree(environment, 0u, MEM_RELEASE);
}

#pragma section(".CRT$XLB", read)
__declspec(allocate(".CRT$XLB")) const PIMAGE_TLS_CALLBACK
    opennt_support_tls_cleanup = opennt_support_thread_detach;
#ifdef _WIN64
#pragma comment(linker, "/include:_tls_used")
#pragma comment(linker, "/include:opennt_support_tls_cleanup")
#else
#pragma comment(linker, "/include:__tls_used")
#pragma comment(linker, "/include:_opennt_support_tls_cleanup")
#endif

/* DIVERGENCE(ADAPTER-WIN32-026): the imported OpenNT RTL owns environment
 * allocation, mutation, replacement and release.  A standalone worker lacks
 * NT4's directly addressable current PEB environment field, so establish one
 * private, page-backed snapshot at TLS initialization.  This is only the
 * finite PEB ingress used by the original clone path; it is never a guest
 * pointer and contains no environment-editing policy. */
BOOL OpenNtRtlRefreshEnvironmentSnapshot(VOID)
{
    PWCHAR source;
    PVOID snapshot;
    PVOID previous;
    SIZE_T units = 0u;

    source = GetEnvironmentStringsW();
    if (source == NULL) return FALSE;
    while (units < 32767u && !(source[units] == L'\0' &&
        source[units + 1u] == L'\0')) ++units;
    if (units == 32767u) {
        FreeEnvironmentStringsW(source);
        return FALSE;
    }
    units += 2u;
    snapshot = VirtualAlloc(NULL, units * sizeof(WCHAR),
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (snapshot != NULL) memcpy(snapshot, source, units * sizeof(WCHAR));
    FreeEnvironmentStringsW(source);
    if (snapshot == NULL) return FALSE;
    previous = opennt_support_thread_state.Parameters.Environment;
    opennt_support_thread_state.Parameters.Environment = snapshot;
    if (previous != NULL) (void)VirtualFree(previous, 0u, MEM_RELEASE);
    return TRUE;
}

static BOOL CALLBACK opennt_support_initialize_lock(PINIT_ONCE once, PVOID parameter, PVOID *context)
{
    (void)once;
    (void)parameter;
    (void)context;
    InitializeCriticalSection(&opennt_support_lock);
    return TRUE;
}

static CRITICAL_SECTION *opennt_support_peb_lock(void)
{
    InitOnceExecuteOnce(&opennt_support_lock_once, opennt_support_initialize_lock, NULL, NULL);
    return &opennt_support_lock;
}

static OPENNT_SUPPORT_THREAD_STATE *opennt_support_thread(void)
{
    OPENNT_SUPPORT_THREAD_STATE *state = &opennt_support_thread_state;
    if (state->Peb.ProcessParameters == NULL) {
        STARTUPINFOW startup;
        DWORD imageCharacters, error = GetLastError();
        GetStartupInfoW(&startup);
        state->Teb.StaticUnicodeString.Buffer = state->StaticBuffer;
        state->Teb.StaticUnicodeBuffer = state->StaticBuffer;
        state->Teb.StaticUnicodeString.MaximumLength = (USHORT)sizeof(state->StaticBuffer);
        state->Parameters.CurrentDirectory.DosPath.Buffer = state->CurrentDirectory;
        state->Parameters.CurrentDirectory.DosPath.MaximumLength = (USHORT)sizeof(state->CurrentDirectory);
        state->Parameters.ImagePathName.Buffer = state->ImagePath;
        state->Parameters.ImagePathName.MaximumLength = (USHORT)sizeof(state->ImagePath);
        imageCharacters = GetModuleFileNameW(NULL, state->ImagePath, ARRAYSIZE(state->ImagePath));
        if (imageCharacters < ARRAYSIZE(state->ImagePath))
            state->Parameters.ImagePathName.Length = (USHORT)(imageCharacters * sizeof(WCHAR));
        state->Parameters.ConsoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);
        state->Parameters.WindowFlags = startup.dwFlags;
        /* GetStartupInfo strings remain owned by the process. */
        RtlInitUnicodeString(&state->Parameters.DesktopInfo, startup.lpDesktop);
        if (state->Parameters.Environment == NULL) (void)OpenNtRtlRefreshEnvironmentSnapshot();
        state->Peb.ProcessParameters = &state->Parameters;
        state->Peb.ProcessHeap = GetProcessHeap();
        state->Peb.ImageBaseAddress = GetModuleHandleW(NULL);
        state->Peb.FastPebLock = opennt_support_peb_lock();
        state->Teb.ClientId.UniqueProcess = (HANDLE)(ULONG_PTR)GetCurrentProcessId();
        state->Teb.ClientId.UniqueThread = (HANDLE)(ULONG_PTR)GetCurrentThreadId();
        SetLastError(error);
    }
    return state;
}

static NTSTATUS opennt_support_last_error_status(void)
{
    DWORD error = GetLastError();
    return error == ERROR_NOT_ENOUGH_MEMORY ? STATUS_NO_MEMORY : STATUS_INVALID_PARAMETER;
}

/* DIVERGENCE(ADAPTER-WIN32-045): OpenNT Redirector reaches three historical
 * CryptoAPI entrypoint spellings through crypt.h.  Modern x86 Advapi32 still
 * exports them (forwarded to CRYPTSP), but its SDK import library deliberately
 * omits those internal names.  Preserve the original NTSTATUS contracts and
 * resolve only the existing public DLL exports; a missing export retains the
 * original unavailable direction rather than synthesizing password material. */
static FARPROC opennt_support_crypt_entry(PCSTR name)
{
    HMODULE module = GetModuleHandleW(L"advapi32.dll");
    if (module == NULL) module = LoadLibraryW(L"advapi32.dll");
    return module == NULL ? NULL : GetProcAddress(module, name);
}

NTSTATUS SystemFunction006(PLM_PASSWORD password,
    PLM_OWF_PASSWORD owf_password)
{
    typedef NTSTATUS (*entry_type)(PLM_PASSWORD, PLM_OWF_PASSWORD);
    entry_type entry = (entry_type)opennt_support_crypt_entry("SystemFunction006");
    return entry == NULL ? STATUS_NOT_IMPLEMENTED : entry(password, owf_password);
}

NTSTATUS SystemFunction012(PLM_OWF_PASSWORD data_password,
    PLM_OWF_PASSWORD key_password, PENCRYPTED_LM_OWF_PASSWORD encrypted_password)
{
    typedef NTSTATUS (*entry_type)(PLM_OWF_PASSWORD, PLM_OWF_PASSWORD,
        PENCRYPTED_LM_OWF_PASSWORD);
    entry_type entry = (entry_type)opennt_support_crypt_entry("SystemFunction012");
    return entry == NULL ? STATUS_NOT_IMPLEMENTED : entry(data_password,
        key_password, encrypted_password);
}

NTSTATUS SystemFunction016(PLM_OWF_PASSWORD owf_password,
    PLM_SESSION_KEY session_key, PENCRYPTED_LM_OWF_PASSWORD encrypted_password)
{
    typedef NTSTATUS (*entry_type)(PLM_OWF_PASSWORD, PLM_SESSION_KEY,
        PENCRYPTED_LM_OWF_PASSWORD);
    entry_type entry = (entry_type)opennt_support_crypt_entry("SystemFunction016");
    return entry == NULL ? STATUS_NOT_IMPLEMENTED : entry(owf_password,
        session_key, encrypted_password);
}

static NTSTATUS opennt_support_convert_to_unicode(PUNICODE_STRING destination, PCOEM_STRING source, UINT code_page, BOOLEAN allocate)
{
    int characters;
    SIZE_T bytes;
    if (destination == NULL || source == NULL || (source->Length != 0 && source->Buffer == NULL)) return STATUS_INVALID_PARAMETER;
    characters = MultiByteToWideChar(code_page, 0, source->Buffer, source->Length, NULL, 0);
    if (characters == 0 && source->Length != 0) return opennt_support_last_error_status();
    bytes = ((SIZE_T)characters + 1u) * sizeof(WCHAR);
    if (bytes > USHRT_MAX) return STATUS_BUFFER_OVERFLOW;
    if (allocate) {
        destination->Buffer = (PWSTR)HeapAlloc(GetProcessHeap(), 0, bytes);
        if (destination->Buffer == NULL) return STATUS_NO_MEMORY;
        destination->MaximumLength = (USHORT)bytes;
    } else if (destination->Buffer == NULL || destination->MaximumLength < bytes) {
        return STATUS_BUFFER_OVERFLOW;
    }
    if (characters != 0 && MultiByteToWideChar(code_page, 0, source->Buffer, source->Length, destination->Buffer, characters) != characters) {
        if (allocate) RtlFreeUnicodeString(destination);
        return opennt_support_last_error_status();
    }
    destination->Buffer[characters] = L'\0';
    destination->Length = (USHORT)(characters * sizeof(WCHAR));
    return 0;
}

static NTSTATUS opennt_support_convert_from_unicode(PANSI_STRING destination, PCUNICODE_STRING source, UINT code_page, BOOLEAN allocate, BOOLEAN counted)
{
    int bytes;
    SIZE_T needed;
    BOOL used_default = FALSE;
    BOOL *default_result = counted && GetOEMCP() != CP_UTF8 ? &used_default : NULL;
    if (destination == NULL || source == NULL || (source->Length != 0 && source->Buffer == NULL) || (source->Length % sizeof(WCHAR)) != 0) return STATUS_INVALID_PARAMETER;
    bytes = WideCharToMultiByte(code_page, 0, source->Buffer, source->Length / sizeof(WCHAR), NULL, 0, NULL, NULL);
    if (bytes == 0 && source->Length != 0) return opennt_support_last_error_status();
    /* XP counted strings have no implicit terminator, including exact-fit
     * buffers. Empty counted input clears the descriptor without allocating. */
    if (counted && bytes == 0) {
        destination->Length = destination->MaximumLength = 0;
        destination->Buffer = NULL;
        return 0;
    }
    needed = (SIZE_T)bytes + (counted ? 0u : 1u);
    if (needed > USHRT_MAX) return counted ? STATUS_INVALID_PARAMETER_2 : STATUS_BUFFER_OVERFLOW;
    if (counted) destination->Length = (USHORT)bytes;
    if (allocate) {
        destination->Buffer = (PCHAR)HeapAlloc(GetProcessHeap(), 0, needed);
        if (destination->Buffer == NULL) return STATUS_NO_MEMORY;
        destination->MaximumLength = (USHORT)needed;
    } else if (destination->Buffer == NULL || destination->MaximumLength < needed) {
        return STATUS_BUFFER_OVERFLOW;
    }
    if (bytes != 0 && WideCharToMultiByte(code_page, 0, source->Buffer, source->Length / sizeof(WCHAR), destination->Buffer, bytes, NULL, default_result) != bytes) {
        if (allocate) RtlFreeAnsiString(destination);
        return opennt_support_last_error_status();
    }
    if (used_default) {
        if (allocate) {
            HeapFree(GetProcessHeap(), 0, destination->Buffer);
            destination->Buffer = NULL;
        }
        return STATUS_UNMAPPABLE_CHARACTER;
    }
    if (!counted) destination->Buffer[bytes] = '\0';
    destination->Length = (USHORT)bytes;
    return 0;
}

POPENNT_SUPPORT_TEB NTAPI opennt_support_current_teb(VOID)
{
    return &opennt_support_thread()->Teb;
}

POPENNT_SUPPORT_PEB NTAPI NtCurrentPeb(VOID)
{
    OPENNT_SUPPORT_THREAD_STATE *state = opennt_support_thread();
    DWORD session;
    DWORD characters = GetCurrentDirectoryW((DWORD)(sizeof(state->CurrentDirectory) / sizeof(state->CurrentDirectory[0])), state->CurrentDirectory);
    if (characters >= (sizeof(state->CurrentDirectory) / sizeof(state->CurrentDirectory[0]))) characters = 0;
    state->Parameters.CurrentDirectory.DosPath.Length = (USHORT)(characters * sizeof(WCHAR));
    state->Parameters.StandardInput = GetStdHandle(STD_INPUT_HANDLE);
    state->Parameters.StandardOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    state->Parameters.StandardError = GetStdHandle(STD_ERROR_HANDLE);
    state->Peb.SessionId = ProcessIdToSessionId(GetCurrentProcessId(), &session)
        ? session : (ULONG)-1;
    return &state->Peb;
}

PVOID NTAPI RtlAllocateHeap(PVOID heap, ULONG flags, SIZE_T size) { return HeapAlloc((HANDLE)heap, flags, size); }
BOOLEAN NTAPI RtlFreeHeap(PVOID heap, ULONG flags, PVOID value) { (void)flags; return (BOOLEAN)HeapFree((HANDLE)heap, 0, value); }
VOID NTAPI RtlInitString(PSTRING value, PCSZ text) { RtlInitAnsiString((PANSI_STRING)value, text); }
VOID NTAPI RtlInitAnsiString(PANSI_STRING value, PCSZ text) { SIZE_T length = text == NULL ? 0u : strlen(text); if (value != NULL) { value->Buffer = (PCHAR)text; value->Length = (USHORT)(length > USHRT_MAX ? USHRT_MAX : length); value->MaximumLength = text == NULL ? 0 : (USHORT)(value->Length == USHRT_MAX ? USHRT_MAX : value->Length + 1u); } }
VOID NTAPI RtlInitUnicodeString(PUNICODE_STRING value, PCWSTR text) { SIZE_T length = text == NULL ? 0u : wcslen(text); if (value != NULL) { value->Buffer = (PWSTR)text; value->Length = (USHORT)(length > (USHRT_MAX / sizeof(WCHAR)) ? 0u : length * sizeof(WCHAR)); value->MaximumLength = text == NULL ? 0 : (USHORT)(value->Length == 0u && length != 0u ? 0u : value->Length + sizeof(WCHAR)); } }
NTSTATUS NTAPI RtlOemStringToUnicodeString(PUNICODE_STRING destination, PCOEM_STRING source, BOOLEAN allocate) {
    OPENNT_SUPPORT_THREAD_STATE *state = opennt_support_thread();
    /* DIVERGENCE(ADAPTER-WIN32-002): the reached OpenNT bodies reuse
     * TEB.StaticUnicodeString as scratch after RtlInitUnicodeString has
     * temporarily pointed it at a caller buffer. Restore adapter-private TLS
     * capacity instead of exposing a real host TEB. */
    if (!allocate && destination == &state->Teb.StaticUnicodeString) {
        destination->Buffer = state->StaticBuffer;
        destination->MaximumLength = (USHORT)sizeof(state->StaticBuffer);
    }
    return opennt_support_convert_to_unicode(destination, source, CP_OEMCP, allocate);
}
NTSTATUS NTAPI RtlAnsiStringToUnicodeString(PUNICODE_STRING destination, PCANSI_STRING source, BOOLEAN allocate) { return opennt_support_convert_to_unicode(destination, (PCOEM_STRING)source, CP_ACP, allocate); }
NTSTATUS NTAPI RtlUnicodeStringToOemString(POEM_STRING destination, PCUNICODE_STRING source, BOOLEAN allocate) { return opennt_support_convert_from_unicode((PANSI_STRING)destination, source, CP_OEMCP, allocate, FALSE); }
NTSTATUS NTAPI RtlUnicodeStringToAnsiString(PANSI_STRING destination, PCUNICODE_STRING source, BOOLEAN allocate) { return opennt_support_convert_from_unicode(destination, source, CP_ACP, allocate, FALSE); }
/* Keep the counted OEM API on the same public code-page provider as the
 * other OEM conversions. Modern NTDLL returned ANSI bytes in the reached
 * LFN path; the guest requires OEM bytes and unmappable-character status. */
NTSTATUS NTAPI RtlUnicodeStringToCountedOemString(POEM_STRING destination, PCUNICODE_STRING source, BOOLEAN allocate) { return opennt_support_convert_from_unicode((PANSI_STRING)destination, source, CP_OEMCP, allocate, TRUE); }
VOID NTAPI RtlFreeUnicodeString(PUNICODE_STRING value) { if (value != NULL && value->Buffer != NULL) HeapFree(GetProcessHeap(), 0, value->Buffer); if (value != NULL) { value->Buffer = NULL; value->Length = value->MaximumLength = 0; } }
VOID NTAPI RtlFreeOemString(POEM_STRING value) { RtlFreeAnsiString((PANSI_STRING)value); }
VOID NTAPI RtlFreeAnsiString(PANSI_STRING value) { if (value != NULL && value->Buffer != NULL) HeapFree(GetProcessHeap(), 0, value->Buffer); if (value != NULL) { value->Buffer = NULL; value->Length = value->MaximumLength = 0; } }
BOOLEAN NTAPI RtlEqualUnicodeString(PCUNICODE_STRING left, PCUNICODE_STRING right, BOOLEAN insensitive) { if (left == NULL || right == NULL || left->Length != right->Length) return FALSE; if (left->Length == 0) return TRUE; return (BOOLEAN)(CompareStringOrdinal(left->Buffer, left->Length / sizeof(WCHAR), right->Buffer, right->Length / sizeof(WCHAR), insensitive) == CSTR_EQUAL); }
ULONG NTAPI RtlGetFullPathName_U(PCWSTR path, ULONG size, PWSTR buffer, PWSTR *part) { DWORD result = GetFullPathNameW(path, size / sizeof(WCHAR), buffer, part); return result * sizeof(WCHAR); }
ULONG NTAPI RtlGetCurrentDirectory_U(ULONG size, PWSTR buffer) { DWORD result = GetCurrentDirectoryW(size / sizeof(WCHAR), buffer); return result * sizeof(WCHAR); }
NTSTATUS NTAPI RtlSetCurrentDirectory_U(PUNICODE_STRING path) { WCHAR local[MAX_PATH + 2]; SIZE_T chars; if (path == NULL || path->Buffer == NULL || (path->Length % sizeof(WCHAR)) != 0) return STATUS_INVALID_PARAMETER; chars = path->Length / sizeof(WCHAR); if (chars >= sizeof(local) / sizeof(local[0])) return STATUS_BUFFER_OVERFLOW; memcpy(local, path->Buffer, path->Length); local[chars] = L'\0'; return SetCurrentDirectoryW(local) ? 0 : opennt_support_last_error_status(); }
VOID NTAPI RtlAcquirePebLock(VOID) { EnterCriticalSection(opennt_support_peb_lock()); }
VOID NTAPI RtlReleasePebLock(VOID) { LeaveCriticalSection(&opennt_support_lock); }
