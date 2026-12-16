#include "package_layout.h"
#include "compat/include/system_root.h"

#include <string.h>
#include <windows.h>

#define APP_COMMAND_SHORT_ROOT_BYTES 64u
#define APP_COMMAND_SYSTEM_FILE_BYTES (MAX_PATH + 12u)
#define APP_NTDOS_COMMAND_VALUE_BYTES 64u

int app_package_layout_validate_command_configuration_root(
    const session *owner)
{
    static const char command_suffix[] = "\\system32\\command.com /p ";
    static const char directory_suffix[] = "\\system32";
    size_t bytes;
    char short_root[APP_COMMAND_SHORT_ROOT_BYTES];
    DWORD short_root_bytes;
    const char *root = session_mvdm_system_root(owner);

    if (root == NULL) return 0;
    /* DIVERGENCE(APP-DIV-014): keep imported cmdconf.c's 64-byte
     * GetShortPathNameA contract untouched.  App rejects a package before
     * original host startup only when the selected executable-relative root
     * cannot be represented by that existing contract; it does not create,
     * shorten, or substitute a path. */
    short_root_bytes = GetShortPathNameA(root, short_root,
        (DWORD)sizeof(short_root));
    if (short_root_bytes == 0u || short_root_bytes >= sizeof(short_root))
        return 0;
    /* NTDOS commnd holds both short roots, the two suffixes and one NUL. */
    if (2u * short_root_bytes + sizeof(command_suffix) - 1u +
            sizeof(directory_suffix) > APP_NTDOS_COMMAND_VALUE_BYTES) return 0;

    /* AUTOEXEC.NT has the longest default name, including its directory. */
    bytes = strlen(root);
    if (root[bytes - 1u] != '\\' && root[bytes - 1u] != '/') ++bytes;
    return bytes + sizeof("system32\\autoexec.nt") <= APP_COMMAND_SYSTEM_FILE_BYTES;
}

int app_package_layout_set_process_media_roots(session *owner)
{
    char system_root[SESSION_FIRMWARE_ROOT_BYTES];
    char firmware_root[SESSION_FIRMWARE_ROOT_BYTES];
    if (compat_system_root_a(system_root, sizeof(system_root)) ||
        compat_product_path_a(L"softpc", firmware_root, sizeof(firmware_root)))
        return 0;
    return session_set_mvdm_system_root(owner, system_root) &&
        session_set_firmware_root(owner, firmware_root);
}
