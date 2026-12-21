#ifndef OPENNT_BASE_DISPATCH_H
#define OPENNT_BASE_DISPATCH_H
#include "common/protocol/vdm_protocol.h"

/* Local materialized message only. The transport must authenticate, validate
 * all variable payloads/resources and bind the registered caller first.
 * This is not a wire decoder or an authentication API. */
NTSTATUS OpenNtBaseDispatchOperation(PCSR_API_MSG, uint32_t, ULONG);

#endif
