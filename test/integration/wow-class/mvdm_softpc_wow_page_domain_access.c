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

/* Synthetic inputs for isolated lifetime tests only. */
int fixture_page_clear_client_desktop(void)
{
    return page_domain_client_desktop(0u, 0u);
}

int fixture_page_collect_observed_windows(void)
{
    ULONG index;
    DWORD saved = GetLastError();
    if (!page_domain_menu_context()) return 0;
    for (index = 1u; index < MVDM_SOFTPC_HANDLE_ENTRY_COUNT - 1u; ++index) {
        ULONG backing = domain.guest_windows[index], window;
        if (!backing) continue;
        if (!page_domain_window_observed(backing)) continue;
        window = page_domain_read_owned_word(backing + MVDM_SOFTPC_WND_HEAD_HANDLE);
        if (IsWindow((HWND)(ULONG_PTR)window) ||
                page_domain_window_referenced(backing + domain.client_delta)) continue;
        /* Native USER has already destroyed this generation. Retain the
         * existing WND/CLS if an outer reader still holds its backing. */
        if (!mvdm_softpc_wow_page_domain_retire_handle((WORD)index, NULL)) return 0;
    }
    if (!mvdm_softpc_wow_page_domain_collect_observed_classes()) return 0;
    SetLastError(saved);
    return 1;
}
int fixture_page_observe_window(unsigned long window,
    unsigned short atom, unsigned long class_style, unsigned long window_extra,
    const char *class_name, unsigned long name_bytes)
{
    ULONG server, existing;
    WORD index = LOWORD(window);
    mvdm_softpc_wow_class_allocation *allocation;
    if (!page_domain_menu_context() || !index || index == 0xffffu)
        return 0;
    existing = window == domain.desktop_handle ?
        domain.guest_desktop_window : domain.guest_windows[index];
    if (existing && (window != domain.desktop_handle ||
            mvdm_cpu_access_current()->read_dword(existing + MVDM_SOFTPC_WND_CLASS)))
        return mvdm_cpu_access_current()->read_dword(existing) == window &&
            mvdm_softpc_wow_page_domain_refresh_window(window);
    if (window == domain.desktop_handle &&
            !mvdm_softpc_wow_page_domain_refresh_window(window)) return 0;
    /* A private sampled CLS is a query view, not a registration or a lookup
     * candidate. No class procedure, native module or task ownership is
     * fabricated. Native USER remains the class/window lifetime owner. */
    server = mvdm_softpc_wow_page_domain_publish_named_class(atom, 0u, 0u,
        0u, 0u, 0u, class_style, 0u, window_extra, 0u, class_name, name_bytes);
    if (!server) return 0;
    allocation = page_domain_class_allocation(server);
    allocation->observed = 1; /* publish_named_class registered this allocation. */
    if (window == domain.desktop_handle) {
        /* The desktop already owns its one WND in client_allocation. Add
         * only the missing query class, never another handle/backing owner. */
        mvdm_cpu_access_current()->store_dword(existing + MVDM_SOFTPC_WND_CLASS, server);
        return 1;
    }
    if (!page_domain_publish_handle(index, HIWORD(window),
            1u, 0u, window, server, NULL, 0)) {
        (void)mvdm_softpc_wow_page_domain_collect_observed_classes();
        return 0;
    }
    return 1;
}

unsigned long fixture_page_publish_menu(ULONG menu, ULONG task,
    ULONG count, const mvdm_softpc_wow_menu_query_item *items)
{
    mvdm_softpc_wow_menu_observation row = {menu, task, 0, count, 1};
    return mvdm_softpc_wow_page_domain_publish_menus(1, &row, count, items) ?
        page_domain_menu_lookup(menu) + domain.client_delta : 0;
}

int fixture_page_replace_window_links(ULONG count,
    const mvdm_softpc_wow_window_links *links, ULONG retired_count,
    const ULONG *retired)
{
    return page_domain_replace_window_links(count, links, retired_count,
        retired, NULL, NULL);
}

int fixture_page_publish_window_links(ULONG count,
    const mvdm_softpc_wow_window_links *links)
{
    return fixture_page_replace_window_links(count, links, 0, NULL);
}

int fixture_page_retire_menu(unsigned long menu)
{
    mvdm_softpc_wow_menu_retirement request = {menu, 0, 0};
    return mvdm_softpc_wow_page_domain_retire_menus(1, &request);
}

int fixture_page_set_client_desktop(
    unsigned long desktop_info, unsigned long delta)
{
    /* Original client/desktop.c uses a separate client view and carries a
     * nonzero server-to-client delta.  A zero delta would turn server-view
     * HANDLEENTRY/DESKTOPINFO pointers into an accidental direct alias and
     * violates the original DispatchClientMessage contract. */
    if (!desktop_info || !delta) return 0;
    return page_domain_client_desktop(desktop_info, delta);
}
