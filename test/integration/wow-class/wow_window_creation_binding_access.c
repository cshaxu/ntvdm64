#include "../../../src/compat/wow_window_creation_binding.c"

HWND WINAPI fixture_window_create_versioned(wow_task_order_thread *context,
    ATOM atom, const CREATESTRUCTA *request, const struct _WW *words,
    BOOL unicode, DWORD version)
{
    return create_bound(context, atom, request, words, NULL, unicode, &version, NULL);
}

HWND WINAPI fixture_window_create_boundW(wow_task_order_thread *context,
    ATOM atom, const CREATESTRUCTW *request, const struct _WW *words,
    const wow_window_dispatch_target *target)
{
    CREATESTRUCTA carrier;
    C_ASSERT(sizeof(CREATESTRUCTA) == sizeof(CREATESTRUCTW));
    if (!request) { SetLastError(ERROR_INVALID_PARAMETER); return NULL; }
    /* Public A/W structures differ only in string pointer types. Copy their
     * representation, never convert or dereference strings in the shared scope. */
    CopyMemory(&carrier, request, sizeof(carrier));
    return create_bound(context, atom, &carrier, words, target, TRUE, NULL, NULL);
}

HWND WINAPI fixture_window_create_boundA(wow_task_order_thread *context,
    ATOM atom, const CREATESTRUCTA *request, const struct _WW *words,
    const wow_window_dispatch_target *target)
{
    return create_bound(context, atom, request, words, target, FALSE, NULL, NULL);
}
