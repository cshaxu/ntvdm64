#include "../../../src/compat/wow/wow_page.c"

unsigned long __cdecl fixture_page_guest_teb(void)
{
    return compat_wow_domain.active ? compat_wow_domain.guest_teb : 0u;
}

int __cdecl fixture_page_is_observed(ULONG window)
{
    compat_wow_window_record *w=*compat_wow_slot(LOWORD(window));
    return w && w->window==window;
}
