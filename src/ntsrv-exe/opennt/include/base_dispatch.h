#pragma once
/* Only the local typed RPC handler chooses the BaseSrv routine. */
NTSTATUS OpenNtBaseDispatchOperation(PCSR_API_MSG, PCSR_API_ROUTINE);
