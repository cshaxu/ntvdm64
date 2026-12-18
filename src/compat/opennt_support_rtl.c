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

#ifndef _NTRTL_
NTSYSAPI PVOID NTAPI RtlAllocateHeap(PVOID, ULONG, SIZE_T);
NTSYSAPI NTSTATUS NTAPI RtlOemStringToUnicodeString(PUNICODE_STRING, PCOEM_STRING, BOOLEAN);
#endif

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

/* The installed native Unicode-to-OEM routines can emit ACP bytes.
 * Preserve CP_OEMCP and the guest counted-string failure contract. */
static NTSTATUS unicode_to_oem(POEM_STRING destination, PCUNICODE_STRING source,
    BOOLEAN allocate, BOOLEAN counted)
{
    int bytes;
    SIZE_T needed;
    BOOL used_default = FALSE;
    BOOL *default_result = counted && GetOEMCP() != CP_UTF8 ? &used_default : NULL;
    if (destination == NULL || source == NULL || (source->Length != 0 && source->Buffer == NULL) || (source->Length % sizeof(WCHAR)) != 0) return STATUS_INVALID_PARAMETER;
    bytes = WideCharToMultiByte(CP_OEMCP, 0, source->Buffer, source->Length / sizeof(WCHAR), NULL, 0, NULL, NULL);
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
        destination->Buffer = (PCHAR)RtlAllocateHeap(GetProcessHeap(), 0, needed);
        if (destination->Buffer == NULL) return STATUS_NO_MEMORY;
        destination->MaximumLength = (USHORT)needed;
    } else if (destination->Buffer == NULL || destination->MaximumLength < needed) {
        return STATUS_BUFFER_OVERFLOW;
    }
    if ((bytes && WideCharToMultiByte(CP_OEMCP, 0, source->Buffer,
            source->Length / sizeof(WCHAR), destination->Buffer, bytes, NULL,
            default_result) != bytes) || used_default) {
        NTSTATUS status = used_default ? STATUS_UNMAPPABLE_CHARACTER :
            opennt_support_last_error_status();
        if (allocate) {
            RtlFreeOemString(destination);
            destination->Buffer = NULL;
        }
        return status;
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

NTSTATUS NTAPI opennt_support_oem_to_unicode(PUNICODE_STRING destination,
    PCOEM_STRING source, BOOLEAN allocate)
{
    OPENNT_SUPPORT_THREAD_STATE *state = opennt_support_thread();
    /* DIVERGENCE(ADAPTER-WIN32-002): the reached OpenNT bodies reuse
     * TEB.StaticUnicodeString as scratch after RtlInitUnicodeString has
     * temporarily pointed it at a caller buffer. Restore adapter-private TLS
     * capacity instead of exposing a real host TEB. */
    if (!allocate && destination == &state->Teb.StaticUnicodeString) {
        destination->Buffer = state->StaticBuffer;
        destination->MaximumLength = (USHORT)sizeof(state->StaticBuffer);
    }
    return RtlOemStringToUnicodeString(destination, source, allocate);
}

NTSTATUS NTAPI RtlUnicodeStringToOemString(POEM_STRING destination,
    PCUNICODE_STRING source, BOOLEAN allocate)
{
    return unicode_to_oem(destination, source, allocate, FALSE);
}

NTSTATUS NTAPI RtlUnicodeStringToCountedOemString(POEM_STRING destination,
    PCUNICODE_STRING source, BOOLEAN allocate)
{
    return unicode_to_oem(destination, source, allocate, TRUE);
}

VOID NTAPI RtlAcquirePebLock(VOID) { EnterCriticalSection(opennt_support_peb_lock()); }
VOID NTAPI RtlReleasePebLock(VOID) { LeaveCriticalSection(&opennt_support_lock); }
