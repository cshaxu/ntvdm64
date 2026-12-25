#pragma once
#include <windows.h>
#include <wchar.h>
#include "common/protocol/task_trace_interface.h"
typedef struct monitor_trace_row { uint32_t index; } monitor_trace_row;
BOOL monitor_trace_order(const common_protocol_task_trace_node *,uint32_t,monitor_trace_row *,uint32_t *);
void monitor_trace_primary(const common_protocol_task_trace_node *,uint32_t,uint64_t,DWORD,WCHAR *,size_t);
PCWSTR monitor_kind(uint32_t);
void monitor_elapsed(uint64_t,uint64_t,WCHAR *);
static inline PCWSTR scrolled_text(PCWSTR text,DWORD skip) {
    while(skip && *text){--skip;++text;}
    return text;
}
