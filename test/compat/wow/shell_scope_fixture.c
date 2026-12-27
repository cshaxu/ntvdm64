/* Compile the actual adapter in this test TU so its private TLS can be
 * observed without adding a production export or test branch. The modern
 * SHELL32 provider is still real; no callback dispatch is mocked. */
#include "../../../src/compat/wow/wow_shell_callback.c"

compat_wow_shell16 WINAPI ShellProbeCurrentCallback(void)
{
    return compat_wow_execute16;
}
