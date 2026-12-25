#include "compat/include/host_context.h"
#include "compat/include/wow_worker_state.h"
BOOL WINAPI wow_user_worker_active(void) {
    return compat_host_context_active(compat_host_context_current());
}
