/* Only taskman.c invokes these after the original USER declarations. */
#define LeaveCrit() pti->host->release_lock(pti)
#define EnterCrit() pti->host->acquire_lock(pti)
#define ClientDeliverUserApc() pti->host->deliver_apc(pti)
#define xxxCallHook(code, wp, lp, hook) pti->host->idle_hook(pti)
#define zzzWakeInputIdle(thread) (thread)->host->wake_input_idle(thread)
#define PtiFromThreadId(id) ptiOld->host->find_thread(ptiOld, id)
