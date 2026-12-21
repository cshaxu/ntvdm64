/* Read-only facts. None of these values grants execution or close authority. */
#ifndef COMMON_PROTOCOL_TASK_TRACE_H
#define COMMON_PROTOCOL_TASK_TRACE_H
#include "common/protocol/vdm_protocol.h"
#define TASK_TRACE_MAX_NODES 256u
#define TASK_TRACE_DIRECT 1u
#define TASK_TRACE_OBSERVED 2u
#define TASK_TRACE_SOURCE_RECORD 1u
#define TASK_TRACE_SOURCE_HOOK 2u
#define TASK_TRACE_SOURCE_DOS 3u
#define TASK_TRACE_LIVE 1u
#define TASK_TRACE_EXITED 2u
#define TASK_TRACE_UNCERTAIN 3u
#define TASK_TRACE_GAP_OBSERVATION 1u
#define TASK_TRACE_TRUNCATED 2u
#define TASK_TRACE_REQUESTED_SUSPENDED 4u
typedef WORKER_TRACE_NODE common_task_trace_node;
#endif
