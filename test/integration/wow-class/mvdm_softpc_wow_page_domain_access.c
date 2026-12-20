#include "../../../src/compat/mvdm_softpc_wow_page_domain.c"

unsigned long __cdecl fixture_page_guest_teb(void)
{
    return domain.active ? domain.guest_teb : 0u;
}

ULONG fixture_callback_token(void) { return domain.callback[1]; }
ULONG fixture_callback_window(void) { return domain.callback[0]; }
int __cdecl fixture_page_is_observed(ULONG window)
{
    window_record *p = current(LOWORD(window));
    return p && !p->managed && p->window == window;
}
