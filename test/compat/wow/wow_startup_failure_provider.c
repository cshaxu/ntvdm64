/* Exercise the first real task-publication failure, before the task is linked.
 * Only the diagnostic DLL sees this substitution. Original retries still run. */
#include <windows.h>
#include "../../../src/compat/wow/wow_task_entry_interface.h"
#include <stdio.h>

static void compat_wow_test_startup_identity(DWORD task)
{
    char path[MAX_PATH], line[96];
    DWORD error = GetLastError(), size, written;
    HANDLE file;
    size = GetEnvironmentVariableA("MVDM_TEST_STARTUP_IDENTITY", path, sizeof(path));
    if (!size || size >= sizeof(path)) return;
    file = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file != INVALID_HANDLE_VALUE) {
        size = (DWORD)sprintf_s(line, sizeof(line), "%lu %lu %lu\r\n",
            GetCurrentProcessId(), GetCurrentThreadId(), task);
        WriteFile(file, line, size, &written, NULL);
        CloseHandle(file);
    }
    SetLastError(error);
}

static BOOL compat_wow_test_startup_reject(WORD task)
{
    compat_wow_test_startup_identity(task);
    SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    return FALSE;
}
#define wow_user_runtime_set_context(t,task,classes) \
    ((mod && !strcmp(mod,"GENPROBE")) ? compat_wow_test_startup_reject(LOWORD(handle)) : \
        wow_user_runtime_set_context(t,task,classes))
#include "../../../src/compat/wow/handlers.c"
