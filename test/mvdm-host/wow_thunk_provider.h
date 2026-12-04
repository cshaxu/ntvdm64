#include "wow32-dll/include/wow_original_thunk.h"
#include "../../src/compat/include/wow_thunk_provider.h"
static const wow_thunk_provider thunk_provider = {
    wow_original_dispatch_exception, wow_original_thunk_capture,
    wow_original_thunk_restore, wow_original_thunk_frame };
