#include "ntvdm-exe/package_layout.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    session instance;
    const char *root, *firmware;
    char expected[SESSION_FIRMWARE_ROOT_BYTES];

    if (argc > 2) return 11;
    session_initialize(&instance, 1u);
    if (app_package_layout_validate_command_configuration_root(&instance) ||
        session_set_mvdm_system_root(&instance, "")) return 1;
    memset(expected, 'x', sizeof(expected));
    expected[sizeof(expected) - 1] = 0;
    if (!session_set_mvdm_system_root(&instance, expected) ||
        app_package_layout_validate_command_configuration_root(&instance)) return 2;
    /* The current drive root always fits the original SHELL value. */
    if (!session_set_mvdm_system_root(&instance, "\\") ||
        !app_package_layout_validate_command_configuration_root(&instance)) return 7;
    if (!app_package_layout_set_process_media_roots(&instance)) return 3;
    root = session_mvdm_system_root(&instance);
    firmware = session_firmware_root(&instance);
    if (!root || !firmware || (argc == 2 && _stricmp(root, argv[1]))) return 4;
    if (sprintf_s(expected, sizeof(expected), "%s%ssoftpc", root,
            root[strlen(root)-1] == '\\' ? "" : "\\") < 0 ||
        _stricmp(expected, firmware)) return 5;
    if (!session_valid(&instance) || !session_dispose(&instance)) return 6;
    return 0;
}
