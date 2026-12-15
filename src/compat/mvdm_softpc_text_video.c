#include "include/mvdm_softpc_text_video.h"
#include "immutable_binding.h"
#include <windows.h>

/* Immutable provider lives for the worker image; bind before original entry.
 * Calls remain synchronous on the existing video owner and synchronization. */
static const mvdm_text_video_provider *binding;

int mvdm_softpc_text_video_bind(const mvdm_text_video_provider *provider)
{
    return compat_bind_once((PVOID volatile *)&binding, provider);
}

static const mvdm_text_video_provider *current_provider(void)
{
    if (!binding) RaiseFailFastException(NULL,NULL,0);
    return binding;
}

int mvdm_softpc_text_video_copy(mvdm_softpc_text_video *copy)
{ return current_provider()->copy(copy); }
void mvdm_softpc_text_video_refresh_palette(void)
{ current_provider()->refresh_palette(); }
int mvdm_softpc_text_video_local(void)
{ return current_provider()->local(); }
