#include <stdio.h>
#include <windows.h>

typedef void (__stdcall *compat_wow_test_set_event_fn)(HANDLE);

int main(int argc, char **argv)
{
    HMODULE module;
    HANDLE registry;
    compat_wow_test_set_event_fn set_event;
    unsigned round;
    if (argc != 2) return 2;
    for (round = 0; round < 8; ++round) {
        SetEnvironmentVariableA("WOW_BRIDGE_TEST_ATTACH", "0");
        SetLastError(ERROR_SUCCESS);
        module = LoadLibraryA(argv[1]);
        if (module) { FreeLibrary(module); return 3; }
        if (GetLastError() != ERROR_DLL_INIT_FAILED) return 4;
        SetEnvironmentVariableA("WOW_BRIDGE_TEST_ATTACH", "1");
        registry = CreateEventA(NULL, TRUE, FALSE, NULL);
        if (!registry) return 5;
        module = LoadLibraryA(argv[1]);
        if (!module) return 6;
        set_event = (compat_wow_test_set_event_fn)GetProcAddress(module, "_test_set_event@4");
        if (!set_event) return 7;
        set_event(registry);
        if (!FreeLibrary(module)) return 8;
        if (WaitForSingleObject(registry, 0) != WAIT_OBJECT_0) return 9;
        CloseHandle(registry);
    }
    puts("WOW_BRIDGE_OS_LOADER attach_false=failed attach_true=loaded unload=1 registry=1 rounds=8");
    return 0;
}
