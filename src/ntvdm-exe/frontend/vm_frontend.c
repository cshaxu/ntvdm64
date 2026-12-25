#include "vm_frontend.h"
#include "compat/vm/mvdm_vm_io_interface.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"

static DWORD ntvdm_exe_forward(void *p,const frontend_base_cancel *channel,const compat_console_io_request *q,
    compat_console_io_reply *r,frontend_base_result *result)
{
    ntvdm_exe_vm_host *h=p;
    HANDLE stop[]={channel->stop,channel->worker,h->cancel,h->pump.broker};
    (void)result;
    if(WaitForSingleObject(h->cancel,0)==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
    return compat_vm_io_dispatch(h->io,stop,q,r);
}
static void ntvdm_exe_complete_io(void *p){compat_vm_io_finish(((ntvdm_exe_vm_host *)p)->io);}

static void ntvdm_exe_dispose(ntvdm_exe_vm_host *h)
{
    HANDLE owned[]={h->cancel,h->pump.notification,h->pump.changed,h->pump.broker};
    for(unsigned i=0;i<ARRAYSIZE(owned);i++)if(owned[i])CloseHandle(owned[i]);
    *h=(ntvdm_exe_vm_host){0};
}

DWORD ntvdm_exe_vm_host_register(ntvdm_exe_vm_host *h,uint64_t vm,uint64_t token,compat_vm_io *io,
    common_protocol_frontend_location *out)
{
    static const frontend_base_ops ops={.dispatch=ntvdm_exe_forward,.finish=ntvdm_exe_complete_io};
    *out=(common_protocol_frontend_location){0};
    if(!h || !io || !token)return ERROR_INVALID_PARAMETER;
    if(h->cancel)return ERROR_ALREADY_EXISTS;
    HANDLE ready=compat_vm_io_ready(io);
    if(!ready || ready==INVALID_HANDLE_VALUE)return ERROR_INVALID_PARAMETER;
    h->io=io;
    h->id=(common_protocol_frontend_location){vm,token};
    frontend_base_service *s=&h->pump;
    *s=(frontend_base_service){.context=h,.ops=&ops,.key=&h->key,.input_ready=ready};
    h->cancel=CreateEventW(NULL,TRUE,FALSE,NULL);
    DWORD rc=h->cancel ? common_base_srv_client_broker_process(&s->broker) : GetLastError();
    if(!rc)rc=common_base_srv_client_register_embedded_frontend(&h->id,&h->key,&s->notification,&s->changed);
    if(rc){ntvdm_exe_dispose(h);return rc;}
    *out=h->id; /* Even a failed start owns a registration. */
    return frontend_base_service_start(s);
}

static BOOL ntvdm_exe_belongs(ntvdm_exe_vm_host *h,const common_protocol_frontend_location *id)
{
    return h->cancel && h->id.vm==id->vm && h->id.incarnation==id->incarnation;
}
DWORD ntvdm_exe_vm_host_launch_context(ntvdm_exe_vm_host *h,const common_protocol_frontend_location *id,HANDLE *src,HANDLE *ctx)
{
    *src=*ctx=NULL;
    if(!ntvdm_exe_belongs(h,id))return ERROR_NOT_FOUND;
    if(!h->pump.thread || WaitForSingleObject(h->cancel,0)!=WAIT_TIMEOUT)return ERROR_INVALID_STATE;
    if(WaitForSingleObject(h->pump.thread,0)!=WAIT_TIMEOUT)return ERROR_OPERATION_ABORTED;
    HANDLE self=GetCurrentProcess();
    if(!DuplicateHandle(self,h->pump.notification,self,src,SYNCHRONIZE,FALSE,0))return GetLastError();
    DWORD rc=common_base_srv_client_acquire_console_context(*src,ctx);
    if(rc){CloseHandle(*src);*src=NULL;}
    return rc;
}

/* A lost RPC reply is immaterial only once this broker has exited.
 * Local callbacks still have to drain, even if the registration is gone. */
static DWORD ntvdm_exe_broker_result(frontend_base_service *s,DWORD error)
{
    return error && WaitForSingleObject(s->broker,0)==WAIT_OBJECT_0 ? 0 : error;
}

DWORD ntvdm_exe_vm_host_retire(ntvdm_exe_vm_host *h,const common_protocol_frontend_location *id)
{
    if(!ntvdm_exe_belongs(h,id))return ERROR_NOT_FOUND;
    if(!SetEvent(h->cancel))return GetLastError();
    frontend_base_service *s=&h->pump;
    DWORD rc=0;
    if(WaitForSingleObject(s->broker,0)==WAIT_TIMEOUT)
        rc=ntvdm_exe_broker_result(s,common_base_srv_client_frontend_notice(&h->key,COMMON_PROTOCOL_FE_NOTICE_CLOSE));
    if(rc)return rc;
    if(s->thread){
        if(WaitForSingleObject(s->thread,INFINITE)!=WAIT_OBJECT_0)return GetLastError();
        rc=frontend_base_service_stop(s);
    }else{
        /* The service never started. Await the broker's final-close decision here. */
        HANDLE signals[]={s->broker,s->changed};
        while(WaitForSingleObject(s->broker,0)==WAIT_TIMEOUT){
            DWORD action=0;
            rc=common_base_srv_client_retire_workerless_frontend(&h->key,&action);
            if(rc){rc=ntvdm_exe_broker_result(s,rc);break;}
            if(action==COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE)break;
            if(WaitForMultipleObjects(2,signals,FALSE,INFINITE)==WAIT_FAILED)return GetLastError();
        }
    }
    if(!rc && WaitForSingleObject(s->broker,0)==WAIT_TIMEOUT)
        rc=ntvdm_exe_broker_result(s,common_base_srv_client_frontend_notice(&h->key,COMMON_PROTOCOL_FE_NOTICE_UNREGISTER));
    if(!rc)ntvdm_exe_dispose(h);
    return rc;
}
