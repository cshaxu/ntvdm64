#include <service_internal.h>
NTSTATUS ntsrv_exe_base_dispatch_operation(PCSR_API_MSG m,PCSR_API_ROUTINE handler)
{
    if(!m || !handler)return STATUS_INVALID_PARAMETER;
    PCSR_THREAD t=compat_server_base_server_request_thread();
    if(!t || !t->Process)return STATUS_ACCESS_DENIED;
    m->h.ClientId=t->ClientId;
    CSR_REPLY_STATUS disposition=0;
    m->ReturnValue=handler(m,&disposition);
    return m->ReturnValue;
}
