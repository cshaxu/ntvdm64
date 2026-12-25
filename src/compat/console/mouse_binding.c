#include "compat/include/host_context.h"
#include "compat/include/mvdm_softpc_mouse_bridge.h"
mvdm_mouse_bridge *mvdm_softpc_mouse_current(void){
    compat_host_context *owner=compat_host_context_current();
    return owner?owner->mouse:NULL;
}
