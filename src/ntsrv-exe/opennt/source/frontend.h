#pragma once
#include <service_internal.h>
#include <stdlib.h>
#include "lib-win32/handle/duplicate_interface.h"
#include "common/base-srv/scope_interface.h"
typedef OPENNT_FRONTEND_ASSOCIATION Link;
typedef OPENNT_FRONTEND_ROUTE Route;
typedef OPENNT_BASE_CONSOLE_CONTEXT Context;
#define EACH(t,p,list,field) for(LIST_ENTRY *p##_entry=(list).Flink,*p##_next;p##_entry!=&(list) && (p##_next=p##_entry->Flink,1);p##_entry=p##_next) \
    for(t *p=CONTAINING_RECORD(p##_entry,t,field);p;p=NULL)
#define ROOTS(p) EACH(Frontend,p,s->frontend_instances,instance_link)
#define WATCHES(p) EACH(Watch,p,s->worker_watches,link)
#define ROUTES(p) EACH(Route,p,s->frontend_routes,link)
#define CONTEXTS(p) EACH(Context,p,s->console_contexts,link)
#define ARGS Peer *c,DWORD pid,DWORD gen
#define LOCK Service *s=c->service; EnterCriticalSection(&s->lock); if(!OpenNtBaseServicePeer(c,pid,gen)) DONE(ERROR_ACCESS_DENIED)
#define DONE(x) do { DWORD result_=(x); LeaveCriticalSection(&s->lock); return result_; }while(0)
#define INSTANCE LOCK; Frontend *f=service_find_frontend(c,key); if(!f) DONE(ERROR_ACCESS_DENIED)
#define RIGHTS (SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION)
static BOOL alive(HANDLE h){return h && WaitForSingleObject(h,0)==WAIT_TIMEOUT;}
static DWORD copy(HANDLE h,HANDLE *out,DWORD rights){
    return DuplicateHandle(GetCurrentProcess(),h,GetCurrentProcess(),out,rights,FALSE,rights?0:DUPLICATE_SAME_ACCESS)?0:GetLastError();
}
static DWORD id(Peer *c){return c->process.SequenceNumber;}
static void wake(Service *s){WakeAllConditionVariable(&s->frontend_changed);}
