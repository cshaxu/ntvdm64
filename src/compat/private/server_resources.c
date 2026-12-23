#include "server.h"
#include <stdlib.h>

__declspec(thread) server_context request;
PCSR_THREAD OpenNtBaseServerRequestThread(void){return request.thread;}
PCSR_THREAD OpenNtBaseBindServerRequestThread(PCSR_THREAD value)
{PCSR_THREAD saved=request.thread;request.thread=value;return saved;}
Reg *OpenNtBaseBindProcessRegistry(Reg *value)
{Reg *saved=request.registry;request.registry=value;return saved;}
OPENNT_BASE_RESOURCE_SCOPE *OpenNtBaseBindResources(OPENNT_BASE_RESOURCE_SCOPE *value)
{OPENNT_BASE_RESOURCE_SCOPE *saved=request.resources;request.resources=value;return saved;}
const OPENNT_BASE_INTERACTIVE_SCOPE *OpenNtBaseBindInteractiveScope(const OPENNT_BASE_INTERACTIVE_SCOPE *value)
{const OPENNT_BASE_INTERACTIVE_SCOPE *saved=request.interactive;request.interactive=value;return saved;}
BOOL OpenNtBaseProcessLogon(HANDLE process,LUID *id)
{
    HANDLE token;TOKEN_STATISTICS details;DWORD size;
    if(!OpenProcessToken(process,TOKEN_QUERY,&token))return FALSE;
    BOOL success=GetTokenInformation(token,TokenStatistics,&details,sizeof details,&size);
    if(success)*id=details.AuthenticationId;
    CloseHandle(token);return success;
}
static BOOL copy_handle(HANDLE src,HANDLE *dest,BOOL child)
{
    HANDLE self=GetCurrentProcess();
    return DuplicateHandle(self,src,self,dest,0,child,DUPLICATE_SAME_ACCESS);
}
static PCSR_PROCESS find_pid(Reg *reg,DWORD pid)
{
    if(reg)for(LIST_ENTRY *it=reg->list.Flink;it!=&reg->list;it=it->Flink){
        PCSR_PROCESS proc=CONTAINING_RECORD(it,CSR_PROCESS,link);
        if(proc->ClientId.UniqueProcess==ULongToHandle(pid))return proc;
    }
    return NULL;
}
PCSR_PROCESS server_process(HANDLE id){return find_pid(request.registry,HandleToULong(id));}
static BOOL registry_result(Reg *reg,DWORD error)
{
    LeaveCriticalSection(&reg->lock);
    if(error)SetLastError(error);
    return !error;
}
BOOL OpenNtBaseInitializeProcessRegistry(Reg *reg)
{
    InitializeListHead(&reg->list);reg->next=0;
    return InitializeCriticalSectionEx(&reg->lock,0,0);
}
BOOL OpenNtBaseProcessRegistryIsEmpty(Reg *reg)
{
    EnterCriticalSection(&reg->lock);
    BOOL empty=IsListEmpty(&reg->list);
    LeaveCriticalSection(&reg->lock);return empty;
}
BOOL OpenNtBaseDestroyProcessRegistry(Reg *reg)
{
    if(!OpenNtBaseProcessRegistryIsEmpty(reg)){SetLastError(ERROR_BUSY);return FALSE;}
    DeleteCriticalSection(&reg->lock);return TRUE;
}
BOOL OpenNtBaseRegisterProcess(Reg *reg,PCSR_PROCESS entry,HANDLE process)
{
    DWORD id=GetProcessId(process);
    if(!id)return FALSE;
    EnterCriticalSection(&reg->lock);
    if(find_pid(reg,id))return registry_result(reg,ERROR_ALREADY_EXISTS);
    if(reg->next==MAXDWORD)return registry_result(reg,ERROR_ARITHMETIC_OVERFLOW);
    if(!copy_handle(process,&entry->ProcessHandle,FALSE))return registry_result(reg,GetLastError());
    entry->ClientId.UniqueProcess=ULongToHandle(id);
    entry->SequenceNumber=++reg->next;
    InsertTailList(&reg->list,&entry->link);
    return registry_result(reg,0);
}
BOOL OpenNtBaseRemoveProcess(Reg *reg,PCSR_PROCESS entry)
{
    EnterCriticalSection(&reg->lock);
    if(entry!=find_pid(reg,HandleToULong(entry->ClientId.UniqueProcess)))return registry_result(reg,ERROR_NOT_FOUND);
    RemoveEntryList(&entry->link);
    CloseHandle(entry->ProcessHandle);entry->ProcessHandle=NULL;
    return registry_result(reg,0);
}
BOOL OpenNtBaseRetainRegisteredProcess(Reg *reg,DWORD pid,DWORD sequence,HANDLE *copy)
{
    if(!pid || !sequence || !copy){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    *copy=NULL;
    EnterCriticalSection(&reg->lock);
    PCSR_PROCESS proc=find_pid(reg,pid);
    if(!proc)return registry_result(reg,ERROR_NOT_FOUND);
    if(proc->SequenceNumber!=sequence)return registry_result(reg,ERROR_ACCESS_DENIED);
    if(WaitForSingleObject(proc->ProcessHandle,0)!=WAIT_TIMEOUT)return registry_result(reg,ERROR_PROCESS_ABORTED);
    return registry_result(reg,copy_handle(proc->ProcessHandle,copy,FALSE)?0:GetLastError());
}

typedef broker_vdm_receipts receipts;
typedef struct {LIST_ENTRY link;HANDLE handle;DWORD key,kind;} resource;
DWORD broker_vdm_receipts_initialize(receipts *set,DWORD epoch)
{
    if(epoch==0)return ERROR_INVALID_PARAMETER;
    *set=(receipts){.generation=epoch};
    InitializeListHead(&set->list);return 0;
}
static DWORD publish(receipts *set,DWORD kind,HANDLE h,DWORD *serial,uint32_t *key)
{
    *key=0;
    if(!set->generation || !kind || kind>BROKER_VDM_WORKER_WAIT)return ERROR_INVALID_PARAMETER;
    DWORD mode;BOOL stream=kind<=BROKER_VDM_STDERR;
    if(*serial>=0x7ffffffeu+(DWORD)stream)return ERROR_ARITHMETIC_OVERFLOW;
    if(h==INVALID_HANDLE_VALUE || !h)return ERROR_INVALID_HANDLE;
    if(stream && GetConsoleMode(h,&mode))return ERROR_NOT_SUPPORTED;
    resource *item=malloc(sizeof *item);
    if(!item)return ERROR_NOT_ENOUGH_MEMORY;
    if(!copy_handle(h,&item->handle,stream)){DWORD rc=GetLastError();free(item);return rc;}
    /* Wait IDs reserve bit zero for the application tag. */
    *serial=stream?*serial+1:(*serial+2)&~1u;
    item->kind=kind;item->key=*key=*serial|(serial==&set->issued?0:0x80000000u);
    InsertTailList(&set->list,&item->link);return 0;
}
DWORD broker_vdm_receipt_accept(receipts *set,DWORD kind,HANDLE h,uint32_t *key)
{return publish(set,kind,h,&set->issued,key);}
static DWORD access_receipt(receipts *set,DWORD epoch,DWORD key,DWORD kind,HANDLE *h,BOOL remove)
{
    if(h)*h=NULL;
    if(!epoch || set->generation!=epoch)return ERROR_ACCESS_DENIED;
    for(LIST_ENTRY *node=set->list.Flink;node!=&set->list;node=node->Flink){
        resource *item=CONTAINING_RECORD(node,resource,link);
        if(key!=item->key)continue;
        if(kind && kind!=item->kind && max(kind,item->kind)>BROKER_VDM_STDERR)return ERROR_ACCESS_DENIED;
        if(!h)CloseHandle(item->handle);
        else *h=item->handle;
        if(remove){RemoveEntryList(node);free(item);}
        return ERROR_SUCCESS;
    }
    return !kind && key && key<=set->issued?ERROR_SUCCESS:ERROR_NOT_FOUND;
}
DWORD broker_vdm_receipt_resolve(receipts *set,DWORD epoch,DWORD key,DWORD kind,HANDLE *h)
{return kind && h?access_receipt(set,epoch,key,kind,h,FALSE):ERROR_INVALID_PARAMETER;}
DWORD broker_vdm_receipt_take(receipts *set,DWORD epoch,DWORD key,DWORD kind,HANDLE *h)
{return kind && h?access_receipt(set,epoch,key,kind,h,TRUE):ERROR_INVALID_PARAMETER;}
DWORD broker_vdm_receipt_revoke(receipts *set,DWORD epoch,DWORD key)
{return access_receipt(set,epoch,key,0,NULL,TRUE);}
void broker_vdm_receipts_drain(receipts *set)
{
    while(!IsListEmpty(&set->list)){
        resource *item=CONTAINING_RECORD(set->list.Flink,resource,link);
        RemoveEntryList(&item->link);CloseHandle(item->handle);free(item);
    }
    set->generation=0;
}
void OpenNtBaseInitializeResourceScope(OPENNT_BASE_RESOURCE_SCOPE *scope,receipts *set,DWORD epoch,DWORD kind,DWORD *counter)
{
    *scope=(OPENNT_BASE_RESOURCE_SCOPE){.next=counter,.role=kind,.generation=epoch,.streams=set};
}
NTSTATUS OpenNtBaseDeliverScopedWait(OPENNT_BASE_RESOURCE_SCOPE *scope,HANDLE event,uint32_t *key)
{
    if(!scope->next || scope->streams->generation!=scope->generation)return STATUS_INVALID_HANDLE;
    DWORD error=publish(scope->streams,scope->role,event,scope->next,key);
    return error?STATUS_NO_MEMORY:STATUS_SUCCESS;
}
NTSTATUS server_redirect(PVDMINFO cmd,BOOL running)
{
    HANDLE *streams[]={&cmd->StdIn,&cmd->StdOut,&cmd->StdErr};
    if(!cmd->StdIn && !cmd->StdOut && !cmd->StdErr)return STATUS_SUCCESS;
    OPENNT_BASE_RESOURCE_SCOPE *scope=request.resources;
    OPENNT_BASE_RECEIPT_ROUTE route=running?scope->resident:scope->reservation;
    if(!route.table)return STATUS_INVALID_HANDLE;
    uint32_t mapped[3]={0},issued[3];
    unsigned count=0;
    EnterCriticalSection(route.lock);
    for(int i=0;i<3;i++){
        HANDLE source=*streams[i],h;
        if(!source)continue;
        for(int j=0;j<i;j++)if(*streams[j]==source)mapped[i]=mapped[j];
        if(mapped[i])continue;
        if(broker_vdm_receipt_resolve(scope->streams,scope->generation,HandleToULong(source),BROKER_VDM_STDIN+i,&h) ||
           broker_vdm_receipt_accept(route.table,BROKER_VDM_STDIN,h,mapped+i)){
            while(count)broker_vdm_receipt_revoke(route.table,route.table->generation,issued[--count]);
            LeaveCriticalSection(route.lock);return STATUS_INVALID_HANDLE;
        }
        issued[count++]=mapped[i];
    }
    LeaveCriticalSection(route.lock);
    for(int k=0;k<3;k++)*streams[k]=ULongToHandle(mapped[k]);
    return STATUS_SUCCESS;
}
