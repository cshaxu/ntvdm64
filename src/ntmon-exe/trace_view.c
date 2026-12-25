#include "trace_view.h"
BOOL ntmon_exe_monitor_trace_order(const common_protocol_task_trace_node *tasks,uint32_t count,ntmon_exe_monitor_trace_row *rows,uint32_t *used) {
    if(!used)return FALSE;
    *used=0;
    if(count>COMMON_PROTOCOL_TASK_TRACE_MAX_NODES || (count && (!tasks || !rows)))return FALSE;
    for(uint32_t i=0;i<count;i++){
        if(tasks[i].state==COMMON_PROTOCOL_TASK_TRACE_EXITED)continue;
        /* Broker order appends directly. Unsigned order - 1 ranks unknown (0) last. */
        uint64_t rank=tasks[i].entered_order-1;
        uint32_t j=(*used)++;
        for(;j && tasks[rows[j-1].index].entered_order-1>rank;--j)rows[j]=rows[j-1];
        rows[j].index=i;
    }
    return TRUE;
}
PCWSTR ntmon_exe_monitor_kind(uint32_t type) {
    static const PCWSTR labels[]={L"DOS",L"WIN16",L"WIN32",L"WIN64"};
    return type<ARRAYSIZE(labels)?labels[type]:L"UNKNOWN";
}
void ntmon_exe_monitor_elapsed(uint64_t start,uint64_t now,WCHAR *dst) {
    uint64_t s=start<now?(now-start)/10000000:0;
    if(start)swprintf_s(dst,32,L"%02llu:%02llu:%02llu",s/3600,s/60%60,s%60);
    else wcscpy_s(dst,32,L"--:--:--");
}
void ntmon_exe_monitor_trace_primary(const common_protocol_task_trace_node *task,uint32_t id,uint64_t now,DWORD skip,WCHAR *dst,size_t size) {
    WCHAR age[32];
    PCWSTR method=task->relation==COMMON_PROTOCOL_TASK_TRACE_DIRECT?L"DIRECT":task->relation==COMMON_PROTOCOL_TASK_TRACE_OBSERVED?L"OBSERVED":L"UNKNOWN";
    ntmon_exe_monitor_elapsed(task->created_filetime,now,age);
    swprintf_s(dst,size,L"%3u %-8ls %-7ls %-10ls %ls",id,method,ntmon_exe_monitor_kind(task->kind),age,
        ntmon_exe_scrolled_text(*task->image?task->image:L"<UNKNOWN>",skip));
}
