#include "compat/include/thread_lifecycle.h"
#include "compat/include/thread_start_compat.h"
#include <stdio.h>
#include <stdlib.h>

static DWORD __cdecl unexpected_entry(LPVOID parameter)
{
    (void)parameter;
    abort();
}

static VOID __cdecl unexpected_void_entry(VOID)
{
    abort();
}

static int invalid_entries_rejected(void)
{
    if (opennt_create_cdecl_thread_named(NULL, 0, NULL, NULL, 0, NULL,
            "invalid-null") != NULL || GetLastError() != ERROR_INVALID_PARAMETER)
        return 0;
    if (opennt_create_void_cdecl_thread_named(NULL, 0, unexpected_void_entry,
            (LPVOID)1, 0, NULL, "invalid-void-parameter") != NULL ||
            GetLastError() != ERROR_INVALID_PARAMETER)
        return 0;
    return 1;
}

int main(void)
{
    if (!invalid_entries_rejected()) return 1;
    if (opennt_create_cdecl_thread_named(NULL, 0, unexpected_entry, NULL,
            0, NULL, "uninitialized") != NULL ||
            GetLastError() != ERROR_INVALID_STATE)
        return 2;
    if (!opennt_thread_initialize() || !opennt_thread_initialize()) return 3;
    if (!invalid_entries_rejected()) return 4;
    puts("THREAD_START_ARGUMENTS invalid_before_after_init=4 uninitialized_rejected=1 repeated_install=1");
    return 0;
}
