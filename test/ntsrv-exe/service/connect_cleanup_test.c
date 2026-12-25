/* Current Connect body with boundary failures; native handles and label cleanup. */
#include <service_internal.h>
#include <assert.h>
static unsigned ntsrv_exe_test_failure,ntsrv_exe_test_events,ntsrv_exe_test_closed,ntsrv_exe_test_labels,ntsrv_exe_test_cleared,ntsrv_exe_test_freed,ntsrv_exe_test_waits,ntsrv_exe_test_bindings;
static HANDLE ntsrv_exe_test_created[3];
static ntsrv_exe_base_worker_watch *ntsrv_exe_test_current_watch;
static HANDLE WINAPI ntsrv_exe_test_create_event(LPSECURITY_ATTRIBUTES a,BOOL manual,BOOL initial,LPCWSTR name)
{
    if(!manual)return CreateEventW(a,manual,initial,name);
    assert(ntsrv_exe_test_events<ARRAYSIZE(ntsrv_exe_test_created));
    ++ntsrv_exe_test_events;
    if(ntsrv_exe_test_events==ntsrv_exe_test_failure){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    ntsrv_exe_test_created[ntsrv_exe_test_events-1]=CreateEventW(a,manual,initial,name);assert(ntsrv_exe_test_created[ntsrv_exe_test_events-1]);
    return ntsrv_exe_test_created[ntsrv_exe_test_events-1];
}
static BOOL WINAPI ntsrv_exe_test_close_handle(HANDLE handle)
{
    for(unsigned i=0;i<3;++i)if(ntsrv_exe_test_created[i]==handle){++ntsrv_exe_test_closed;ntsrv_exe_test_created[i]=NULL;}
    return CloseHandle(handle);
}
static void ntsrv_exe_test_capture(ntsrv_exe_base_worker_watch *watch)
{
    ntsrv_exe_test_current_watch=watch;
    for(unsigned i=0;i<2;++i){
        ntsrv_exe_base_management_label *label=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*label));
        assert(label);InsertTailList(&watch->management_labels,&label->link);++ntsrv_exe_test_labels;
    }
}
static void ntsrv_exe_test_clear_labels(ntsrv_exe_base_worker_watch *watch)
{
    ntsrv_exe_service_clear_management_labels(watch);
    assert(IsListEmpty(&watch->management_labels));ntsrv_exe_test_cleared+=ntsrv_exe_test_labels;
}
static BOOL WINAPI ntsrv_exe_test_free_memory(HANDLE heap,DWORD flags,LPVOID value)
{
    if(value && value==ntsrv_exe_test_current_watch){ntsrv_exe_test_current_watch=NULL;assert(ntsrv_exe_test_cleared==2 && ntsrv_exe_test_closed==(ntsrv_exe_test_failure<=3 ? ntsrv_exe_test_failure-1 : 3));++ntsrv_exe_test_freed;}
    return HeapFree(heap,flags,value);
}
static BOOL WINAPI ntsrv_exe_test_register_wait(PHANDLE wait,HANDLE object,WAITORTIMERCALLBACK callback,
    PVOID context,ULONG timeout,ULONG flags)
{
    (void)wait;(void)object;(void)callback;(void)context;(void)timeout;(void)flags;
    ++ntsrv_exe_test_waits;SetLastError(ERROR_ACCESS_DENIED);return FALSE;
}
static DWORD ntsrv_exe_test_bind_watch(ntsrv_exe_base_worker_watch *watch,ntsrv_exe_frontend_instance *root)
{ (void)watch;(void)root;++ntsrv_exe_test_bindings;return ERROR_INVALID_HANDLE; }
#define CreateEventW ntsrv_exe_test_create_event
#define CloseHandle ntsrv_exe_test_close_handle
#define HeapFree ntsrv_exe_test_free_memory
#define RegisterWaitForSingleObject ntsrv_exe_test_register_wait
#define ntsrv_exe_service_capture_initial_management_labels ntsrv_exe_test_capture
#define ntsrv_exe_service_clear_management_labels ntsrv_exe_test_clear_labels
#define ntsrv_exe_service_bind_frontend_watch ntsrv_exe_test_bind_watch
#include "ntsrv-exe/service/worker_registry.c"
#include "ntsrv-exe/service/service_core.c"
#undef CreateEventW
#undef CloseHandle
#undef HeapFree
#undef RegisterWaitForSingleObject
#undef ntsrv_exe_service_capture_initial_management_labels
#undef ntsrv_exe_service_clear_management_labels
#undef ntsrv_exe_service_bind_frontend_watch
int main(void)
{
    for(ntsrv_exe_test_failure=1;ntsrv_exe_test_failure<=5;++ntsrv_exe_test_failure){
        ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
        ntsrv_exe_base_connection *connection=NULL;DWORD generation=0;
        ntsrv_exe_frontend_instance root={0};ntsrv_exe_frontend_route route={0};
        assert(service);ntsrv_exe_test_events=ntsrv_exe_test_closed=ntsrv_exe_test_labels=ntsrv_exe_test_cleared=ntsrv_exe_test_freed=ntsrv_exe_test_waits=ntsrv_exe_test_bindings=0;
        ntsrv_exe_test_current_watch=NULL;ZeroMemory(ntsrv_exe_test_created,sizeof(ntsrv_exe_test_created));
        uint64_t reservation;
        assert(!ntsrv_exe_base_reservation_create_kind(service->reservations,1,1,0,(HANDLE)(ULONG_PTR)1,
            NTSRV_EXE_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&reservation));
        assert(!ntsrv_exe_base_reservation_prepare_worker(service->reservations,reservation,1,1,GetCurrentProcess()));
        root.embedded=TRUE;route.root=&root;route.worker=GetCurrentProcess();
        if(ntsrv_exe_test_failure==5)InsertTailList(&service->frontend_routes,&route.link);
        assert(ntsrv_exe_base_service_connect(service,GetCurrentProcess(),&connection,&generation)==
            (DWORD)(ntsrv_exe_test_failure<=3 ? ERROR_NOT_ENOUGH_MEMORY : ntsrv_exe_test_failure==4 ? ERROR_ACCESS_DENIED : ERROR_INVALID_HANDLE));
        assert(ntsrv_exe_base_reservations_is_empty(service->reservations));
        assert(!connection && !generation && ntsrv_exe_test_freed==1 && ntsrv_exe_test_cleared==2);
        assert(ntsrv_exe_test_events==(ntsrv_exe_test_failure<=3 ? ntsrv_exe_test_failure : 3));
        assert(ntsrv_exe_test_waits==(ntsrv_exe_test_failure==4) && ntsrv_exe_test_bindings==(ntsrv_exe_test_failure==5));
        assert(IsListEmpty(&service->connections) && IsListEmpty(&service->worker_watches));
        if(ntsrv_exe_test_failure==5)RemoveEntryList(&route.link);
        assert(ntsrv_exe_base_service_stop(service));
    }
    puts("CONNECT-CLEANUP-PASS cases=5 labels=10 owned-events=9");return 0;
}
