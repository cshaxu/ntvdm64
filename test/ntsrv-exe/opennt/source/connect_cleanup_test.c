/* Current Connect body with boundary failures; native handles and label cleanup. */
#include <service_internal.h>
#include <assert.h>
static unsigned failure,events,closed,labels,cleared,freed,waits,bindings;
static HANDLE created[3];
static OPENNT_BASE_WORKER_WATCH *current_watch;
static DWORD claim(OPENNT_BASE_RESERVATIONS *state,DWORD pid,DWORD generation,
    uint64_t *reservation,ULONG *task,HANDLE *console,OPENNT_BASE_WORKER_KIND *kind,
    DWORD *type,HANDLE *worker)
{
    (void)state;(void)pid;(void)generation;
    *reservation=1;*task=0;*console=failure==5 ? (HANDLE)(ULONG_PTR)1 : NULL;
    *kind=OPENNT_BASE_WORKER_NATIVE;*type=OPENNT_BASE_NATIVE_LAUNCH_WIN32_CUI;
    return DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
        worker,0,FALSE,DUPLICATE_SAME_ACCESS) ? 0 : GetLastError();
}
static HANDLE WINAPI create_event(LPSECURITY_ATTRIBUTES a,BOOL manual,BOOL initial,LPCWSTR name)
{
    ++events;
    if(events==failure){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    created[events-1]=CreateEventW(a,manual,initial,name);assert(created[events-1]);
    return created[events-1];
}
static BOOL WINAPI close_handle(HANDLE handle)
{
    for(unsigned i=0;i<3;++i)if(created[i]==handle){++closed;created[i]=NULL;}
    return CloseHandle(handle);
}
static void capture(OPENNT_BASE_WORKER_WATCH *watch)
{
    current_watch=watch;
    for(unsigned i=0;i<2;++i){
        OPENNT_BASE_MANAGEMENT_LABEL *label=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*label));
        assert(label);InsertTailList(&watch->management_labels,&label->link);++labels;
    }
}
static void clear_labels(OPENNT_BASE_WORKER_WATCH *watch)
{
    service_clear_management_labels(watch);
    assert(IsListEmpty(&watch->management_labels));cleared+=labels;
}
static BOOL WINAPI free_memory(HANDLE heap,DWORD flags,LPVOID value)
{
    if(value==current_watch){assert(cleared==2 && closed==(failure<=3 ? failure-1 : 3));++freed;}
    return HeapFree(heap,flags,value);
}
static BOOL WINAPI register_wait(PHANDLE wait,HANDLE object,WAITORTIMERCALLBACK callback,
    PVOID context,ULONG timeout,ULONG flags)
{
    (void)wait;(void)object;(void)callback;(void)context;(void)timeout;(void)flags;
    ++waits;SetLastError(ERROR_ACCESS_DENIED);return FALSE;
}
static DWORD bind_watch(OPENNT_BASE_WORKER_WATCH *watch,OPENNT_FRONTEND_INSTANCE *root)
{ (void)watch;(void)root;++bindings;return ERROR_INVALID_HANDLE; }
#define OpenNtBaseServiceConnect tested_connect
#define OpenNtBaseReservationClaimWorkerKind claim
#define CreateEventW create_event
#define CloseHandle close_handle
#define HeapFree free_memory
#define RegisterWaitForSingleObject register_wait
#define service_capture_initial_management_labels capture
#define service_clear_management_labels clear_labels
#define service_bind_frontend_watch bind_watch
#define service_free_worker_watch tested_free_watch
#include "watch-free.inc"
#include "connect.inc"
#undef service_free_worker_watch
#undef OpenNtBaseServiceConnect
#undef OpenNtBaseReservationClaimWorkerKind
#undef CreateEventW
#undef CloseHandle
#undef HeapFree
#undef RegisterWaitForSingleObject
#undef service_capture_initial_management_labels
#undef service_clear_management_labels
#undef service_bind_frontend_watch
int main(void)
{
    for(failure=1;failure<=5;++failure){
        OPENNT_BASE_SERVICE *service=OpenNtBaseServiceStart();
        OPENNT_BASE_CONNECTION *connection=NULL;DWORD generation=0;
        OPENNT_FRONTEND_INSTANCE root={0};OPENNT_FRONTEND_ROUTE route={0};
        assert(service);events=closed=labels=cleared=freed=waits=bindings=0;
        current_watch=NULL;ZeroMemory(created,sizeof(created));
        root.embedded=TRUE;route.root=&root;route.worker=GetCurrentProcess();
        if(failure==5)InsertTailList(&service->frontend_routes,&route.link);
        assert(tested_connect(service,GetCurrentProcess(),&connection,&generation)==
            (DWORD)(failure<=3 ? ERROR_NOT_ENOUGH_MEMORY : failure==4 ? ERROR_ACCESS_DENIED : ERROR_INVALID_HANDLE));
        assert(!connection && !generation && freed==1 && cleared==2);
        assert(events==(failure<=3 ? failure : 3));
        assert(waits==(failure==4) && bindings==(failure==5));
        assert(IsListEmpty(&service->connections) && IsListEmpty(&service->worker_watches));
        if(failure==5)RemoveEntryList(&route.link);
        assert(OpenNtBaseServiceStop(service));
    }
    puts("CONNECT-CLEANUP-PASS cases=5 labels=10 owned-events=9");return 0;
}
