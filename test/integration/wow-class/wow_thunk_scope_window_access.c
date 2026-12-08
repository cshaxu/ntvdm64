#include "../../support/wow_window_access_fixture_provider.h"

/* Keep the client layout declarations separate from the original thunk precomp header.
 * Both include the unguarded original WOWUSER declarations. */
BOOL WINAPI wow_thunk_scope_bind_window_access(void)
{
    return wow_window_access_bind(&wow_fixture_window_access_provider);
}
