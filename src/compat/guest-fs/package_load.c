#include "compat/guest-fs/mvdm_package_load_interface.h"
#include "lib-win32/process-image/resource_id_interface.h"
#include "compat/base/process_path_interface.h"
#include "lib/base/text_interface.h"

HMODULE WINAPI compat_guest_fs_package_load(PCSTR image)
{
    /* Original XP images are verified with the media and have no NTVDM_VERSION. */
    static const struct { PCSTR name; BOOL versioned; } images[] = {
        {"WOW32.DLL", TRUE}, {"VDMREDIR.DLL", TRUE},
        {"NTVDMD.DLL", FALSE}, {"VCDEX.DLL", FALSE}, {"VJOY.DLL", FALSE}
    };
    PCSTR leaf = image, sep;
    while ((sep = strpbrk(leaf, "\\/:")) != NULL) leaf = sep + 1;
    for (unsigned i = 0; i < ARRAYSIZE(images); ++i) {
        PCSTR name = images[i].name;
        size_t stem = strlen(name) - 4;
        if (_strnicmp(name, leaf, stem)) continue;
        if (leaf[stem] && !lib_base_text_ascii_equal(".dll", leaf + stem)) continue;
        WCHAR path[MAX_PATH];
        DWORD rc = compat_base_image_path(name, path);
        if (!rc && images[i].versioned) rc = lib_win32_process_image_match_version(path);
        if (!rc) return LoadLibraryW(path);
        SetLastError(rc);
        return NULL;
    }
    return LoadLibraryA(image);
}
