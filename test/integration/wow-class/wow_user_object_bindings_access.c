#ifndef WOW_FIXTURE_OBSERVED_OWNER
#include "../../../src/compat/wow_user_object_bindings.c"
#endif

BOOL WINAPI fixture_user_window_project_graph(const HWND *roots, ULONG root_count)
{
    return project_graph(roots, root_count, NULL, 0);
}
