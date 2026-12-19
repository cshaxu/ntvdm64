#include "../../../src/compat/wow_class_client_bindings.c"

ATOM WINAPI fixture_class_client_register(wow_class_client_context *context,
    WNDCLASSA *wc, DWORD *words)
{
    return register_class(context, wc, words, FALSE);
}
