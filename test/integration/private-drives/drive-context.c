/* Exercise the exact private selector, including the error return and output. */
#include "compat/private/guest_fs.c"

DWORD fixture_select_context(compat_guest_drives **context)
{
    return selected(context) ? ERROR_SUCCESS : GetLastError();
}
