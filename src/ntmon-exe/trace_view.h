#pragma once
#include <windows.h>
#include <wchar.h>
#include "common/protocol/task_trace_interface.h"
typedef struct ntmon_exe_monitor_trace_row { uint32_t index; } ntmon_exe_monitor_trace_row;
BOOL ntmon_exe_monitor_trace_order(const common_protocol_task_trace_node *,uint32_t,ntmon_exe_monitor_trace_row *,uint32_t *);
void ntmon_exe_monitor_trace_primary(const common_protocol_task_trace_node *,uint32_t,uint64_t,DWORD,WCHAR *,size_t);
PCWSTR ntmon_exe_monitor_kind(uint32_t);
void ntmon_exe_monitor_elapsed(uint64_t,uint64_t,WCHAR *);
static inline PCWSTR ntmon_exe_scrolled_text(PCWSTR text,DWORD skip) {
    while(skip && *text){--skip;++text;}
    return text;
}
