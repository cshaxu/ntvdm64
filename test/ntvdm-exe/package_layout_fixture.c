#include "ntvdm-exe/package_layout.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    ntvdm_exe_session instance;
    const char *root;
    char expected[COMPAT_WORKER_SYSTEM_ROOT_BYTES];

    if (argc > 2) return 11;
    ntvdm_exe_session_initialize(&instance, 1u);
    if (ntvdm_exe_app_package_layout_validate_command_configuration_root(&instance) ||
        ntvdm_exe_session_set_mvdm_system_root(&instance, "")) return 1;
    memset(expected, 'x', sizeof(expected));
    expected[sizeof(expected) - 1] = 0;
    if (!ntvdm_exe_session_set_mvdm_system_root(&instance, expected) ||
        ntvdm_exe_app_package_layout_validate_command_configuration_root(&instance)) return 2;
    /* The current drive root always fits the original SHELL value. */
    if (!ntvdm_exe_session_set_mvdm_system_root(&instance, "\\") ||
        !ntvdm_exe_app_package_layout_validate_command_configuration_root(&instance)) return 7;
    if (!ntvdm_exe_app_package_layout_set_process_media_roots(&instance)) return 3;
    root = ntvdm_exe_session_mvdm_system_root(&instance);
    if (!root || (argc == 2 && _stricmp(root, argv[1]))) return 4;
    if (!ntvdm_exe_session_valid(&instance) || !ntvdm_exe_session_dispose_with_reason(&instance,NULL,NULL)) return 6;
    return 0;
}
