#pragma once
#include <service_internal.h>
#include <stdlib.h>
#include "lib-win32/handle/duplicate_interface.h"
#include "common/base-srv/scope_interface.h"
typedef ntsrv_exe_frontend_association ntsrv_exe_link_t;
typedef ntsrv_exe_frontend_route ntsrv_exe_route_t;
typedef ntsrv_exe_base_console_context ntsrv_exe_context_t;
#define NTSRV_EXE_EACH(t,p,list,field) for(LIST_ENTRY *p##_entry=(list).Flink,*p##_next;p##_entry!=&(list) && (p##_next=p##_entry->Flink,1);p##_entry=p##_next) \
    for(t *p=CONTAINING_RECORD(p##_entry,t,field);p;p=NULL)
#define NTSRV_EXE_ROOTS(p) NTSRV_EXE_EACH(ntsrv_exe_frontend_t,p,s->frontend_instances,instance_link)
#define NTSRV_EXE_WATCHES(p) NTSRV_EXE_EACH(ntsrv_exe_watch_t,p,s->worker_watches,link)
#define NTSRV_EXE_ROUTES(p) NTSRV_EXE_EACH(ntsrv_exe_route_t,p,s->frontend_routes,link)
#define NTSRV_EXE_CONTEXTS(p) NTSRV_EXE_EACH(ntsrv_exe_context_t,p,s->console_contexts,link)
#define NTSRV_EXE_ARGS ntsrv_exe_peer_t *c,DWORD pid,DWORD gen
#define NTSRV_EXE_LOCK ntsrv_exe_service_t *s=c->service; EnterCriticalSection(&s->lock); if(!ntsrv_exe_base_service_peer(c,pid,gen)) NTSRV_EXE_DONE(ERROR_ACCESS_DENIED)
#define NTSRV_EXE_DONE(x) do { DWORD result_=(x); LeaveCriticalSection(&s->lock); return result_; }while(0)
#define NTSRV_EXE_INSTANCE NTSRV_EXE_LOCK; ntsrv_exe_frontend_t *f=ntsrv_exe_service_find_frontend(c,key); if(!f) NTSRV_EXE_DONE(ERROR_ACCESS_DENIED)
#define NTSRV_EXE_RIGHTS (SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION)
static BOOL ntsrv_exe_alive(HANDLE h){return h && WaitForSingleObject(h,0)==WAIT_TIMEOUT;}
static DWORD ntsrv_exe_copy(HANDLE h,HANDLE *out,DWORD rights){
    return DuplicateHandle(GetCurrentProcess(),h,GetCurrentProcess(),out,rights,FALSE,rights?0:DUPLICATE_SAME_ACCESS)?0:GetLastError();
}
static DWORD ntsrv_exe_id(ntsrv_exe_peer_t *c){return c->process.SequenceNumber;}
static void ntsrv_exe_wake(ntsrv_exe_service_t *s){WakeAllConditionVariable(&s->frontend_changed);}
