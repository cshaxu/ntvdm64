/* Exercise the exact private selector, including the error return and output. */
#include "compat/guest-fs/guest_fs.c"

DWORD fixture_select_context(compat_guest_fs_drives **context)
{
    return compat_guest_fs_selected(context) ? ERROR_SUCCESS : GetLastError();
}
