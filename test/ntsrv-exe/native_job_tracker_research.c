#include "native_job_tracker_research.h"
#include <winternl.h>

typedef NTSTATUS (NTAPI *ntsrv_exe_test_nt_query_information_process)(HANDLE,
    PROCESSINFOCLASS,PVOID,ULONG,PULONG);
typedef struct ntsrv_exe_test_native_job_node ntsrv_exe_test_native_job_node;
struct ntsrv_exe_test_native_job_tracker {
    HANDLE port,thread;
    CRITICAL_SECTION lock;
    LIST_ENTRY nodes;
    ntsrv_exe_test_native_job_report report;
};
struct ntsrv_exe_test_native_job_node {
    LIST_ENTRY link;
    ntsrv_exe_test_native_job_tracker *tracker;
    HANDLE job;
    void *owner;
    DWORD generation;
    DWORD request;
    DWORD root_process;
    BOOL bound;
};
static void ntsrv_exe_test_native_list_initialize(LIST_ENTRY *head)
{ head->Flink=head->Blink=head; }
static BOOL ntsrv_exe_test_native_list_empty(const LIST_ENTRY *head)
{ return head->Flink==head; }
static void ntsrv_exe_test_native_list_insert_tail(LIST_ENTRY *head,LIST_ENTRY *entry)
{
    entry->Blink=head->Blink;entry->Flink=head;
    head->Blink->Flink=entry;head->Blink=entry;
}
static void ntsrv_exe_test_native_list_remove(LIST_ENTRY *entry)
{ entry->Blink->Flink=entry->Flink;entry->Flink->Blink=entry->Blink; }
static LIST_ENTRY *ntsrv_exe_test_native_list_remove_head(LIST_ENTRY *head)
{ LIST_ENTRY *entry=head->Flink;ntsrv_exe_test_native_list_remove(entry);return entry; }
static DWORD ntsrv_exe_test_native_parent_process(DWORD process)
{
    PROCESS_BASIC_INFORMATION information;
    ntsrv_exe_test_nt_query_information_process query;
    HANDLE handle;DWORD parent=0;
    query=(ntsrv_exe_test_nt_query_information_process)GetProcAddress(
        GetModuleHandleW(L"ntdll.dll"),"NtQueryInformationProcess");
    if(!query)return 0;
    handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,process);
    if(!handle)return 0;
    if(query(handle,ProcessBasicInformation,&information,sizeof(information),NULL)>=0)
        parent=(DWORD)(ULONG_PTR)information.Reserved3;
    CloseHandle(handle);return parent;
}
static void ntsrv_exe_test_native_job_node_delete(ntsrv_exe_test_native_job_node *node)
{
    if(node->job)CloseHandle(node->job);
    HeapFree(GetProcessHeap(),0,node);
}
static DWORD WINAPI ntsrv_exe_test_native_job_completion_thread(void *context)
{
    ntsrv_exe_test_native_job_tracker *tracker=context;
    for(;;) {
        DWORD event=0,payload=0;ULONG_PTR key=0;LPOVERLAPPED overlapped=NULL;
        ntsrv_exe_test_native_job_node *node;void *owner=NULL;
        if(!GetQueuedCompletionStatus(tracker->port,&event,&key,&overlapped,INFINITE))continue;
        if(!key && !overlapped)return 0;
        node=(ntsrv_exe_test_native_job_node *)key;
        payload=(DWORD)(ULONG_PTR)overlapped;
        EnterCriticalSection(&tracker->lock);owner=node->owner;LeaveCriticalSection(&tracker->lock);
        if(owner && event==JOB_OBJECT_MSG_NEW_PROCESS)
            tracker->report(owner,node->generation,node->request,event,payload,
                ntsrv_exe_test_native_parent_process(payload),node->root_process);
        else if(owner && event==JOB_OBJECT_MSG_EXIT_PROCESS)
            tracker->report(owner,node->generation,node->request,event,payload,0,node->root_process);
        else if(event==JOB_OBJECT_MSG_ACTIVE_PROCESS_ZERO) {
            if(owner)tracker->report(owner,node->generation,node->request,event,0,0,node->root_process);
            EnterCriticalSection(&tracker->lock);
            ntsrv_exe_test_native_list_remove(&node->link);node->owner=NULL;
            LeaveCriticalSection(&tracker->lock);
            ntsrv_exe_test_native_job_node_delete(node);
        }
    }
}
DWORD ntsrv_exe_test_native_job_tracker_open(ntsrv_exe_test_native_job_tracker **output,
    ntsrv_exe_test_native_job_report report)
{
    ntsrv_exe_test_native_job_tracker *tracker;
    if(!output || !report)return ERROR_INVALID_PARAMETER;
    *output=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*tracker));
    if(!*output)return ERROR_NOT_ENOUGH_MEMORY;
    tracker=*output;tracker->report=report;InitializeCriticalSection(&tracker->lock);
    ntsrv_exe_test_native_list_initialize(&tracker->nodes);
    tracker->port=CreateIoCompletionPort(INVALID_HANDLE_VALUE,NULL,0,1);
    if(!tracker->port)goto fail;
    tracker->thread=CreateThread(NULL,0,ntsrv_exe_test_native_job_completion_thread,tracker,0,NULL);
    if(tracker->thread)return ERROR_SUCCESS;
fail:
    { DWORD error=GetLastError();if(tracker->port)CloseHandle(tracker->port);
      DeleteCriticalSection(&tracker->lock);HeapFree(GetProcessHeap(),0,tracker);*output=NULL;return error; }
}
DWORD ntsrv_exe_test_native_job_tracker_create(ntsrv_exe_test_native_job_tracker *tracker,void *owner,
    DWORD generation,DWORD request)
{
    JOBOBJECT_ASSOCIATE_COMPLETION_PORT association;
    ntsrv_exe_test_native_job_node *node;
    if(!tracker || !owner || !request)return ERROR_INVALID_PARAMETER;
    node=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*node));
    if(!node)return ERROR_NOT_ENOUGH_MEMORY;
    node->tracker=tracker;node->owner=owner;node->generation=generation;node->request=request;
    node->job=CreateJobObjectW(NULL,NULL);
    if(!node->job)goto fail;
    association.CompletionKey=node;association.CompletionPort=tracker->port;
    if(!SetInformationJobObject(node->job,JobObjectAssociateCompletionPortInformation,
        &association,sizeof(association)))goto fail;
    EnterCriticalSection(&tracker->lock);ntsrv_exe_test_native_list_insert_tail(&tracker->nodes,&node->link);
    LeaveCriticalSection(&tracker->lock);return ERROR_SUCCESS;
fail:
    { DWORD error=GetLastError();ntsrv_exe_test_native_job_node_delete(node);return error; }
}
static ntsrv_exe_test_native_job_node *ntsrv_exe_test_native_job_find(ntsrv_exe_test_native_job_tracker *tracker,
    void *owner,DWORD generation,DWORD request)
{
    LIST_ENTRY *link;
    for(link=tracker->nodes.Flink;link!=&tracker->nodes;link=link->Flink) {
        ntsrv_exe_test_native_job_node *node=CONTAINING_RECORD(link,ntsrv_exe_test_native_job_node,link);
        if(node->owner==owner && node->generation==generation && node->request==request)return node;
    }
    return NULL;
}
DWORD ntsrv_exe_test_native_job_tracker_assign(ntsrv_exe_test_native_job_tracker *tracker,void *owner,
    DWORD generation,DWORD request,HANDLE process)
{
    ntsrv_exe_test_native_job_node *node;DWORD error=ERROR_NOT_FOUND;
    if(!tracker || !process)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&tracker->lock);
    node=ntsrv_exe_test_native_job_find(tracker,owner,generation,request);
    if(node && !node->bound) {
        if(AssignProcessToJobObject(node->job,process)) {
            node->root_process=GetProcessId(process);node->bound=TRUE;error=ERROR_SUCCESS;
        }
        else error=GetLastError();
    }
    LeaveCriticalSection(&tracker->lock);return error;
}
void ntsrv_exe_test_native_job_tracker_discard(ntsrv_exe_test_native_job_tracker *tracker,void *owner,
    DWORD generation,DWORD request)
{
    ntsrv_exe_test_native_job_node *node=NULL;if(!tracker)return;
    EnterCriticalSection(&tracker->lock);node=ntsrv_exe_test_native_job_find(tracker,owner,generation,request);
    if(node && !node->bound)ntsrv_exe_test_native_list_remove(&node->link);else node=NULL;
    LeaveCriticalSection(&tracker->lock);if(node)ntsrv_exe_test_native_job_node_delete(node);
}
void ntsrv_exe_test_native_job_tracker_close(ntsrv_exe_test_native_job_tracker *tracker)
{
    if(!tracker)return;
    PostQueuedCompletionStatus(tracker->port,0,0,NULL);WaitForSingleObject(tracker->thread,INFINITE);
    CloseHandle(tracker->thread);CloseHandle(tracker->port);
    while(!ntsrv_exe_test_native_list_empty(&tracker->nodes)) {
        ntsrv_exe_test_native_job_node *node=CONTAINING_RECORD(ntsrv_exe_test_native_list_remove_head(&tracker->nodes),
            ntsrv_exe_test_native_job_node,link);ntsrv_exe_test_native_job_node_delete(node);
    }
    DeleteCriticalSection(&tracker->lock);HeapFree(GetProcessHeap(),0,tracker);
}
