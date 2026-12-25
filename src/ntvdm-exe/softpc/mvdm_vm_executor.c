#include "mvdm_vm_executor.h"
#include "compat/include/host_context.h"
#include "compat/console/console_endpoint_interface.h"
#include <stdlib.h>

typedef struct {
    compat_vm_rundown *queue;
    compat_vm_input_job row;
    compat_vm_continuation *task;
    compat_vm_io *io;
    compat_command_launch *request;
    compat_vm_text *text;
} ntvdm_exe_work;

DWORD ntvdm_exe_mvdm_vm_executor_create(ntvdm_exe_mvdm_vm_executor **out)
{
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=calloc(1,sizeof(**out));
    if(!*out)return ERROR_NOT_ENOUGH_MEMORY;
    InitializeSRWLock(&(*out)->lock);
    InitializeConditionVariable(&(*out)->changed);
    return 0;
}
void ntvdm_exe_mvdm_vm_executor_destroy(ntvdm_exe_mvdm_vm_executor *q)
{
    DWORD rc=compat_vm_rundown_close(q);
    if(rc)ExitProcess(rc);
    free(q);
}

/* Same generation cannot reenter. A recycled VM waits only for its older jobs. */
static BOOL ntvdm_exe_conflicts(compat_vm_rundown *q,compat_vm_input_job *row,BOOL admission)
{
    for(compat_vm_input_job *p=q->jobs;p;p=p->next)
        if(p->vm==row->vm && (admission ? p->generation==row->generation : p->token<row->token))return TRUE;
    return FALSE;
}
static void CALLBACK ntvdm_exe_run_job(PTP_CALLBACK_INSTANCE callback,void *ptr)
{
    ntvdm_exe_work *w=ptr;
    compat_vm_rundown *q=w->queue;
    compat_vm_input_job *row=&w->row;
    compat_vm_completion result={0};
    ntvdm_exe_vm_host endpoint={0};
    common_protocol_frontend_location id={0};
    DWORD rc,code=0;
    (void)callback;
    AcquireSRWLockExclusive(&q->lock);
    while(ntvdm_exe_conflicts(q,row,FALSE))
        if(!SleepConditionVariableSRW(&q->changed,&q->lock,INFINITE,0))ExitProcess(GetLastError());
    ReleaseSRWLockExclusive(&q->lock);
    rc=WaitForSingleObject(compat_vm_continuation_invalidated(w->task),0);
    if(rc==WAIT_TIMEOUT){
        result.error=ntvdm_exe_vm_host_register(&endpoint,row->vm,row->token,w->io,&id);
        if(!result.error)result.error=ntvdm_exe_mvdm_vm_command_execute(w->task,w->request,&endpoint,&id,&code);
        result.exit_code=code;
    }else result.error=rc==WAIT_FAILED ? GetLastError() : ERROR_OPERATION_ABORTED;

    AcquireSRWLockExclusive(&q->lock);
    row->finishing=TRUE;
    ReleaseSRWLockExclusive(&q->lock);
    if(id.incarnation && (rc=ntvdm_exe_vm_host_retire(&endpoint,&id)))ExitProcess(rc);
    rc=compat_vm_input_return(row->input,row->vm,row->generation);
    if(!result.error)result.error=rc==ERROR_NOT_FOUND ? ERROR_OPERATION_ABORTED : rc;

    AcquireSRWLockExclusive(&q->lock);
    compat_vm_input_job **at=&q->jobs;
    while(*at!=row)at=&(*at)->next;
    *at=row->next;
    ReleaseSRWLockExclusive(&q->lock);
    compat_vm_io_destroy(w->io);
    compat_command_launch_destroy(w->request);
    compat_vm_text_destroy(w->text);
    rc=compat_vm_continuation_complete(w->task,&result);
    if(rc && rc!=ERROR_OPERATION_ABORTED)ExitProcess(rc);
    compat_vm_continuation_release(w->task);
    free(w);
    AcquireSRWLockExclusive(&q->lock);
    --q->active;
    WakeAllConditionVariable(&q->changed);
    ReleaseSRWLockExclusive(&q->lock);
}

DWORD ntvdm_exe_mvdm_vm_executor_submit(void *context,uint32_t vm,compat_command_launch *request,
    compat_vm_text *text,uint64_t *token)
{
    compat_vm_rundown *q=context;
    if(!token)return ERROR_INVALID_PARAMETER;
    *token=0;
    if(!q || !request || !text)return ERROR_INVALID_PARAMETER;
    ntvdm_exe_work *w=calloc(1,sizeof(*w));
    if(!w)return ERROR_NOT_ENOUGH_MEMORY;
    w->queue=q;w->request=request;w->text=text;
    compat_vm_input_job *row=&w->row;
    row->vm=vm;
    /* ICA callbacks cannot run under the queue lock. */
    DWORD rc=compat_vm_continuation_begin(vm,&row->token,&w->task);
    if(!rc)rc=compat_vm_io_create(text,w->task,"VM command",&w->io);
    if(!rc){
        compat_host_context *host=compat_host_context_current();
        compat_vm_io_bind_modal(w->io,compat_console_window_modal,host ? host->console_endpoint : NULL);
        row->input=compat_vm_io_input(w->io);
        row->generation=compat_vm_continuation_generation(w->task);
        AcquireSRWLockExclusive(&q->lock);
        if(q->closing)rc=ERROR_OPERATION_ABORTED;
        else if(q->active==MAXDWORD)rc=ERROR_ARITHMETIC_OVERFLOW;
        else if(ntvdm_exe_conflicts(q,row,TRUE))rc=ERROR_BUSY;
        else if(!TrySubmitThreadpoolCallback(ntvdm_exe_run_job,w,NULL))rc=GetLastError();
        else{
            row->next=q->jobs;q->jobs=row;
            ++q->active;*token=row->token;
        }
        ReleaseSRWLockExclusive(&q->lock);
    }
    if(rc){
        compat_vm_io_destroy(w->io);
        compat_vm_continuation_abandon(w->task);
        compat_vm_continuation_release(w->task);
        free(w);
    }
    return rc;
}
