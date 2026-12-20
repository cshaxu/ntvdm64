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

/* Observe the committed or pinned generation without publishing a worker API. */
int __cdecl fixture_read_window_view(ULONG backing,
    mvdm_softpc_wow_window_observation *row)
{
    mvdm_softpc_wow_window_borrow *borrow;
    mvdm_softpc_wow_window_observation value;
    DWORD saved = GetLastError();
    if (!row) { SetLastError(ERROR_INVALID_PARAMETER); return 0; }
    if (!page_domain_menu_context() ||
            !(borrow = window_borrow_find(backing)) || !borrow->references) {
        SetLastError(ERROR_INVALID_STATE); return 0;
    }
    if (!copy_window_observation(backing, borrow, &value)) return 0;
    *row = value;
    SetLastError(saved);
    return 1;
}
