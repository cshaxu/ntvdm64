#ifndef WOW_FIXTURE_OBSERVED_OWNER
#include "../../../src/compat/wow_window_words_binding.c"
#endif

BOOL WINAPI fixture_window_procedure_read(HWND window, DWORD *procedure)
{
    wow_window_words_binding *binding;
    wow_window_dispatch_target target;
    DWORD native, error;
    if (!procedure) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    binding = wow_window_words_acquire(window);
    if (!binding) return FALSE;
    native = (DWORD)GetWindowLongA(window, GWL_WNDPROC);
    error = GetLastError();
    if (native) *procedure = wow_window_entry_guest_target((WNDPROC)native, &target) ?
        target.procedure : native;
    wow_window_words_release(binding);
    SetLastError(error);
    return native != 0;
}

BOOL WINAPI fixture_window_words_detach_if(HWND window, wow_window_words_binding *expected)
{
    return detach_matching(window, expected);
}
