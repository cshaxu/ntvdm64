unsigned long long fixture_partial_edge_reads;
#define WOW_COUNT_PARTIAL_EDGE() (++fixture_partial_edge_reads)
#include "../../../src/compat/mvdm_softpc_wow_page_domain.c"

int __cdecl fixture_page_is_observed(unsigned long window)
{
    ULONG backing = page_domain_window_lookup(window);
    return backing && page_domain_window_observed(backing);
}

unsigned long __cdecl fixture_page_guest_teb(void)
{
    return domain.active ? domain.guest_teb : 0u;
}
