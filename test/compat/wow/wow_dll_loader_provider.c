/* Controlled provider for the current return/cleanup bridge projection. */
#include <windows.h>

static HANDLE compat_wow_test_registry_event;

static unsigned char __stdcall compat_wow_test_provider_result(unsigned long reason)
{
    char value[2];
    return reason != DLL_PROCESS_ATTACH ||
        (GetEnvironmentVariableA("WOW_BRIDGE_TEST_ATTACH", value, sizeof(value)) == 1 && value[0] == '1');
}

/* BOOLEAN is returned in AL; deliberately poison the upper EAX bytes. */
__declspec(naked) BOOLEAN __stdcall W32DllInitialize(void *instance,
    unsigned long reason, void *reserved)
{
    __asm {
        push dword ptr [esp+8]
        call compat_wow_test_provider_result
        or eax, 0a55a0000h
        ret 12
    }
}

__declspec(dllexport) void __stdcall test_set_event(HANDLE registry)
{
    compat_wow_test_registry_event = registry;
}

void __stdcall compat_wow_registry_binding_shutdown(void) { if (compat_wow_test_registry_event) SetEvent(compat_wow_test_registry_event); }
