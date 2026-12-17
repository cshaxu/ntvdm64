#ifndef MVDM_STANDALONE_WORKER_H
#define MVDM_STANDALONE_WORKER_H

#include <windows.h>
#include "ntvdm-exe/frontend/vm_frontend.h"

/* Host bridge control only. Never infer VM identity from the current CPU or
 * borrow a guest pointer. The owner outlives original worker shutdown. */
DWORD mvdm_standalone_worker_close_frontends(void);

#endif
