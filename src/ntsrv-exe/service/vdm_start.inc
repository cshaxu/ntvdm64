#include "common/base-srv/scope_interface.h"

typedef struct {
    ntsrv_exe_peer_t *owner;
    DWORD pid,gen,type,task;
    HANDLE frontend,parent,attachment;
    uint32_t receipt;
} ntsrv_exe_vdm_start;

static DWORD ntsrv_exe_admit_vdm(void *context,HANDLE process)
{
    ntsrv_exe_vdm_start *v=context;
    ntsrv_exe_peer_t *p=v->owner;
    DWORD error=ntsrv_exe_base_service_update(p,v->pid,v->gen,v->type,v->task,0,&v->parent,&v->receipt);
    if(!error && !v->parent){
        EnterCriticalSection(&p->service->lock);
        error=ntsrv_exe_exclusive_parent(p,process,&v->parent,&v->receipt);
        LeaveCriticalSection(&p->service->lock);
    }
    if(!error && v->frontend && (v->type&~BINARY_SUBTYPE_MASK)==BINARY_TYPE_DOS)
        error=ntsrv_exe_base_service_request_frontend(p,v->pid,v->gen,v->frontend);
    if(!error && v->parent && !DuplicateHandle(GetCurrentProcess(),v->parent,GetCurrentProcess(),
        &v->attachment,SYNCHRONIZE,FALSE,0))error=GetLastError();
    return error;
}

static DWORD ntsrv_exe_launch_vdm(ntsrv_exe_vdm_start *v,uint64_t key,PCWSTR environment,WORD show,HANDLE *worker)
{
    WCHAR image[MAX_PATH],command[MAX_VDM_CFG_LINE+32];
    char kernel[MAX_PATH];
    DWORD type=v->type&~BINARY_SUBTYPE_MASK;
    DWORD error=compat_guest_fs_product_path_w(L"system32\\ntvdm.exe",image,ARRAYSIZE(image));
    if(!error && type!=BINARY_TYPE_DOS)
        error=compat_guest_fs_product_path_a(L"system32\\krnl386",kernel,ARRAYSIZE(kernel));
    if(error)return error;
    UNICODE_STRING line;
    ULONG reserve=0;
    if(!BaseGetVdmConfigInfo("ntvdm.exe",kernel,v->task,type,&line,&reserve))return GetLastError();
    int length=swprintf_s(command,ARRAYSIZE(command),L"ntvdm.exe --id=%lu%s",
        common_base_srv_broker_run16_id,line.Buffer+wcslen(L"\"ntvdm.exe\""));
    RtlFreeUnicodeString(&line);
    if(length<0)return ERROR_BAD_LENGTH;
    STARTUPINFOW startup={sizeof(startup)};
    startup.dwFlags=STARTF_USESHOWWINDOW;
    startup.wShowWindow=show;
    /* DOS opens virtual CONIN$ and CONOUT$ only without inherited character devices. */
    return ntsrv_exe_broker_worker_start(v->owner,v->pid,v->gen,key,image,command,(void *)environment,
        CREATE_UNICODE_ENVIRONMENT|(type==BINARY_TYPE_DOS ? DETACHED_PROCESS : CREATE_NO_WINDOW),&startup,ntsrv_exe_admit_vdm,v,worker);
}

DWORD ntsrv_exe_base_service_start_vdm_worker(ntsrv_exe_peer_t *p,DWORD pid,DWORD gen,DWORD chars,PCWSTR env,
    DWORD show,HANDLE frontend,HANDLE *worker,HANDLE *parent,DWORD *receipt)
{
    *worker=*parent=NULL;
    *receipt=0;
    if(!env || chars<2 || chars>65536 || env[chars-1] || env[chars-2] || show>USHRT_MAX)
        return ERROR_INVALID_PARAMETER;
    NTSRV_EXE_BEGIN_CALL();
    ntsrv_exe_vdm_start start={p,pid,gen,p->pending_vdm_binary,p->task,frontend};
    uint64_t key;
    DWORD error=ntsrv_exe_base_service_create_reservation(p,pid,gen,p->task,&key);
    if(error)return ntsrv_exe_leave_call(s,error);
    LeaveCriticalSection(&s->lock);
    error=ntsrv_exe_launch_vdm(&start,key,env,(WORD)show,worker);
    if(error){
        if(start.attachment)CloseHandle(start.attachment);
        ntsrv_exe_base_service_update(p,pid,gen,start.type,start.task,
            start.parent ? VDM_FULLY_CREATED : VDM_PARTIALLY_CREATED,&start.parent,&start.receipt);
        ntsrv_exe_base_service_release_reservation(p,pid,gen,key);
    }else{
        *parent=start.attachment;
        *receipt=start.receipt;
    }
    return error;
}
