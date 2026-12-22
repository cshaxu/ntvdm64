#pragma once
#include <windows.h>
#include "common/protocol/task_trace.h"
typedef struct monitor_trace_row {uint32_t index;} monitor_trace_row;
/* Presentation only: filter confirmed exits, then order by broker entry. */
BOOL monitor_trace_order(const common_task_trace_node *,uint32_t,monitor_trace_row *,uint32_t *);
static inline PCWSTR scrolled_text(PCWSTR text,DWORD offset)
{
    DWORD length;
    if(!offset)return text;
    length=(DWORD)lstrlenW(text);
    return text+(offset<length ? offset : length);
}
void monitor_trace_primary(const common_task_trace_node *,uint32_t,uint64_t,DWORD,WCHAR *,size_t);
PCWSTR monitor_kind(uint32_t);
void monitor_elapsed(uint64_t,uint64_t,WCHAR *);
