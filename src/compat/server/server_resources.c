#include "../xp-abi/server.h"
#include <stdlib.h>

__declspec(thread) compat_server_context compat_server_request;
PCSR_THREAD compat_server_base_server_request_thread(void){return compat_server_request.thread;}
PCSR_THREAD compat_server_base_bind_server_request_thread(PCSR_THREAD value)
{PCSR_THREAD saved=compat_server_request.thread;compat_server_request.thread=value;return saved;}
compat_base_registry_ref *compat_base_bind_process_registry(compat_base_registry_ref *value)
{compat_base_registry_ref *saved=compat_server_request.registry;compat_server_request.registry=value;return saved;}
compat_server_base_resource_scope *compat_server_base_bind_resources(compat_server_base_resource_scope *value)
{compat_server_base_resource_scope *saved=compat_server_request.resources;compat_server_request.resources=value;return saved;}
const compat_base_interactive_scope *compat_base_bind_interactive_scope(const compat_base_interactive_scope *value)
{const compat_base_interactive_scope *saved=compat_server_request.interactive;compat_server_request.interactive=value;return saved;}
BOOL compat_base_process_logon(HANDLE process,LUID *id)
{
    HANDLE token;TOKEN_STATISTICS details;DWORD size;
    if(!OpenProcessToken(process,TOKEN_QUERY,&token))return FALSE;
    BOOL success=GetTokenInformation(token,TokenStatistics,&details,sizeof details,&size);
    if(success)*id=details.AuthenticationId;
    CloseHandle(token);return success;
}
static BOOL compat_server_copy_handle(HANDLE src,HANDLE *dest,BOOL child)
{
    HANDLE self=GetCurrentProcess();
    return DuplicateHandle(self,src,self,dest,0,child,DUPLICATE_SAME_ACCESS);
}
static PCSR_PROCESS compat_server_find_pid(compat_base_registry_ref *reg,DWORD pid)
{
    if(reg)for(LIST_ENTRY *it=reg->list.Flink;it!=&reg->list;it=it->Flink){
        PCSR_PROCESS proc=CONTAINING_RECORD(it,CSR_PROCESS,link);
        if(proc->ClientId.UniqueProcess==ULongToHandle(pid))return proc;
    }
    return NULL;
}
PCSR_PROCESS compat_server_process(HANDLE id){return compat_server_find_pid(compat_server_request.registry,HandleToULong(id));}
static BOOL compat_server_registry_result(compat_base_registry_ref *reg,DWORD error)
{
    LeaveCriticalSection(&reg->lock);
    if(error)SetLastError(error);
    return !error;
}
BOOL compat_base_initialize_process_registry(compat_base_registry_ref *reg)
{
    InitializeListHead(&reg->list);reg->next=0;
    return InitializeCriticalSectionEx(&reg->lock,0,0);
}
BOOL compat_base_process_registry_is_empty(compat_base_registry_ref *reg)
{
    EnterCriticalSection(&reg->lock);
    BOOL empty=IsListEmpty(&reg->list);
    LeaveCriticalSection(&reg->lock);return empty;
}
BOOL compat_base_destroy_process_registry(compat_base_registry_ref *reg)
{
    if(!compat_base_process_registry_is_empty(reg)){SetLastError(ERROR_BUSY);return FALSE;}
    DeleteCriticalSection(&reg->lock);return TRUE;
}
BOOL compat_base_register_process(compat_base_registry_ref *reg,PCSR_PROCESS entry,HANDLE process)
{
    DWORD id=GetProcessId(process);
    if(!id)return FALSE;
    EnterCriticalSection(&reg->lock);
    if(compat_server_find_pid(reg,id))return compat_server_registry_result(reg,ERROR_ALREADY_EXISTS);
    if(reg->next==MAXDWORD)return compat_server_registry_result(reg,ERROR_ARITHMETIC_OVERFLOW);
    if(!compat_server_copy_handle(process,&entry->ProcessHandle,FALSE))return compat_server_registry_result(reg,GetLastError());
    entry->ClientId.UniqueProcess=ULongToHandle(id);
    entry->SequenceNumber=++reg->next;
    InsertTailList(&reg->list,&entry->link);
    return compat_server_registry_result(reg,0);
}
BOOL compat_base_remove_process(compat_base_registry_ref *reg,PCSR_PROCESS entry)
{
    EnterCriticalSection(&reg->lock);
    if(entry!=compat_server_find_pid(reg,HandleToULong(entry->ClientId.UniqueProcess)))return compat_server_registry_result(reg,ERROR_NOT_FOUND);
    RemoveEntryList(&entry->link);
    CloseHandle(entry->ProcessHandle);entry->ProcessHandle=NULL;
    return compat_server_registry_result(reg,0);
}
BOOL compat_base_retain_registered_process(compat_base_registry_ref *reg,DWORD pid,DWORD sequence,HANDLE *copy)
{
    if(!pid || !sequence || !copy){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    *copy=NULL;
    EnterCriticalSection(&reg->lock);
    PCSR_PROCESS proc=compat_server_find_pid(reg,pid);
    if(!proc)return compat_server_registry_result(reg,ERROR_NOT_FOUND);
    if(proc->SequenceNumber!=sequence)return compat_server_registry_result(reg,ERROR_ACCESS_DENIED);
    if(WaitForSingleObject(proc->ProcessHandle,0)!=WAIT_TIMEOUT)return compat_server_registry_result(reg,ERROR_PROCESS_ABORTED);
    return compat_server_registry_result(reg,compat_server_copy_handle(proc->ProcessHandle,copy,FALSE)?0:GetLastError());
}

typedef compat_base_broker_vdm_receipts compat_server_receipts;
typedef struct {LIST_ENTRY link;HANDLE handle;DWORD key,kind;} compat_server_resource;
DWORD compat_base_broker_vdm_receipts_initialize(compat_server_receipts *set,DWORD epoch)
{
    if(epoch==0)return ERROR_INVALID_PARAMETER;
    *set=(compat_server_receipts){.generation=epoch};
    InitializeListHead(&set->list);return 0;
}
static DWORD compat_server_publish(compat_server_receipts *set,DWORD kind,HANDLE h,DWORD *serial,uint32_t *key)
{
    *key=0;
    if(!set->generation || !kind || kind>COMPAT_BASE_BROKER_VDM_WORKER_WAIT)return ERROR_INVALID_PARAMETER;
    DWORD mode;BOOL stream=kind<=COMPAT_BASE_BROKER_VDM_STDERR;
    if(*serial>=0x7ffffffeu+(DWORD)stream)return ERROR_ARITHMETIC_OVERFLOW;
    if(h==INVALID_HANDLE_VALUE || !h)return ERROR_INVALID_HANDLE;
    if(stream && GetConsoleMode(h,&mode))return ERROR_NOT_SUPPORTED;
    compat_server_resource *item=malloc(sizeof *item);
    if(!item)return ERROR_NOT_ENOUGH_MEMORY;
    if(!compat_server_copy_handle(h,&item->handle,stream)){DWORD rc=GetLastError();free(item);return rc;}
    /* Wait IDs reserve bit zero for the application tag. */
    *serial=stream?*serial+1:(*serial+2)&~1u;
    item->kind=kind;item->key=*key=*serial|(serial==&set->issued?0:0x80000000u);
    InsertTailList(&set->list,&item->link);return 0;
}
DWORD compat_base_broker_vdm_receipt_accept(compat_server_receipts *set,DWORD kind,HANDLE h,uint32_t *key)
{return compat_server_publish(set,kind,h,&set->issued,key);}
static DWORD compat_server_access_receipt(compat_server_receipts *set,DWORD epoch,DWORD key,DWORD kind,HANDLE *h,BOOL remove)
{
    if(h)*h=NULL;
    if(!epoch || set->generation!=epoch)return ERROR_ACCESS_DENIED;
    for(LIST_ENTRY *node=set->list.Flink;node!=&set->list;node=node->Flink){
        compat_server_resource *item=CONTAINING_RECORD(node,compat_server_resource,link);
        if(key!=item->key)continue;
        if(kind && kind!=item->kind && max(kind,item->kind)>COMPAT_BASE_BROKER_VDM_STDERR)return ERROR_ACCESS_DENIED;
        if(!h)CloseHandle(item->handle);
        else *h=item->handle;
        if(remove){RemoveEntryList(node);free(item);}
        return ERROR_SUCCESS;
    }
    return !kind && key && key<=set->issued?ERROR_SUCCESS:ERROR_NOT_FOUND;
}
DWORD compat_base_broker_vdm_receipt_resolve(compat_server_receipts *set,DWORD epoch,DWORD key,DWORD kind,HANDLE *h)
{return kind && h?compat_server_access_receipt(set,epoch,key,kind,h,FALSE):ERROR_INVALID_PARAMETER;}
DWORD compat_base_broker_vdm_receipt_take(compat_server_receipts *set,DWORD epoch,DWORD key,DWORD kind,HANDLE *h)
{return kind && h?compat_server_access_receipt(set,epoch,key,kind,h,TRUE):ERROR_INVALID_PARAMETER;}
DWORD compat_base_broker_vdm_receipt_revoke(compat_server_receipts *set,DWORD epoch,DWORD key)
{return compat_server_access_receipt(set,epoch,key,0,NULL,TRUE);}
void compat_base_broker_vdm_receipts_drain(compat_server_receipts *set)
{
    while(!IsListEmpty(&set->list)){
        compat_server_resource *item=CONTAINING_RECORD(set->list.Flink,compat_server_resource,link);
        RemoveEntryList(&item->link);CloseHandle(item->handle);free(item);
    }
    set->generation=0;
}
void compat_server_base_initialize_resource_scope(compat_server_base_resource_scope *scope,compat_server_receipts *set,DWORD epoch,DWORD kind,DWORD *counter)
{
    *scope=(compat_server_base_resource_scope){.next=counter,.role=kind,.generation=epoch,.streams=set};
}
NTSTATUS compat_server_base_deliver_scoped_wait(compat_server_base_resource_scope *scope,HANDLE event,uint32_t *key)
{
    if(!scope->next || scope->streams->generation!=scope->generation)return STATUS_INVALID_HANDLE;
    DWORD error=compat_server_publish(scope->streams,scope->role,event,scope->next,key);
    return error?STATUS_NO_MEMORY:STATUS_SUCCESS;
}
NTSTATUS compat_server_redirect(PVDMINFO cmd,BOOL running)
{
    HANDLE *streams[]={&cmd->StdIn,&cmd->StdOut,&cmd->StdErr};
    if(!cmd->StdIn && !cmd->StdOut && !cmd->StdErr)return STATUS_SUCCESS;
    compat_server_base_resource_scope *scope=compat_server_request.resources;
    compat_server_base_receipt_route route=running?scope->resident:scope->reservation;
    if(!route.table)return STATUS_INVALID_HANDLE;
    uint32_t mapped[3]={0},issued[3];
    unsigned count=0;
    EnterCriticalSection(route.lock);
    for(int i=0;i<3;i++){
        HANDLE source=*streams[i],h;
        if(!source)continue;
        for(int j=0;j<i;j++)if(*streams[j]==source)mapped[i]=mapped[j];
        if(mapped[i])continue;
        if(compat_base_broker_vdm_receipt_resolve(scope->streams,scope->generation,HandleToULong(source),COMPAT_BASE_BROKER_VDM_STDIN+i,&h) ||
           compat_base_broker_vdm_receipt_accept(route.table,COMPAT_BASE_BROKER_VDM_STDIN,h,mapped+i)){
            while(count)compat_base_broker_vdm_receipt_revoke(route.table,route.table->generation,issued[--count]);
            LeaveCriticalSection(route.lock);return STATUS_INVALID_HANDLE;
        }
        issued[count++]=mapped[i];
    }
    LeaveCriticalSection(route.lock);
    for(int k=0;k<3;k++)*streams[k]=ULongToHandle(mapped[k]);
    return STATUS_SUCCESS;
}
