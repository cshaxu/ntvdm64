#include "../../../src/compat/private/wow_page.c"

unsigned long __cdecl fixture_page_guest_teb(void)
{
    return domain.active ? domain.guest_teb : 0u;
}

int __cdecl fixture_page_is_observed(ULONG window)
{
    window_record *w=*slot(LOWORD(window));
    return w && w->window==window;
}
