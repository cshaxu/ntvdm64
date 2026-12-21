#include "compat/include/mvdm_softpc_mouse_bridge.h"
#include "compat/include/host_context.h"
mvdm_mouse_bridge *mvdm_softpc_mouse_current(void)
{
    compat_host_context *h=compat_host_context_current();
    return h?h->mouse:NULL;
}
