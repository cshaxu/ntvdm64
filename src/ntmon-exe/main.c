#include <stdio.h>
#include <stddef.h>
#include "common/base-srv/management_client_interface.h"
#include "common/protocol/management_interface.h"
#include "trace_view.h"

enum { MONITOR_MODAL_ROWS=10 };
typedef DTASKMGR_WORKER Row;
typedef DTASKMGR_KEY Key;
typedef struct {
    common_rpc_management client;
    Key selected_key,confirm_key,trace_key;
    DWORD selected_row,first_visible,horizontal_offset,horizontal_limit;
    DWORD trace_first,trace_count,trace_offset,trace_limit;
    DWORD confirm_pid,status,action_error;
} MONITOR_STATE;

/* Only the packed scalar prefixes are comparable. Exclude reserved fields and string tails. */
C_ASSERT(sizeof(Key)==24 && offsetof(Row,image)==88 && offsetof(WORKER_TRACE_NODE,reserved)==44);
static BOOL same_key(const Key *a,const Key *b){return !memcmp(a,b,sizeof(Key));}
static BOOL same_rows(const Row *a,ULONG n,const Row *b,ULONG m) {
    if(n!=m)return FALSE;
    for(;n;--n,++a,++b)
        if(memcmp(a,b,offsetof(Row,image)) || a->frontend_vm!=b->frontend_vm || wcscmp(a->image,b->image))return FALSE;
    return TRUE;
}
static BOOL same_trace(const WORKER_TRACE_NODE *a,ULONG n,const WORKER_TRACE_NODE *b,ULONG m) {
    if(n!=m)return FALSE;
    for(;n;--n,++a,++b)
        if(memcmp(a,b,offsetof(WORKER_TRACE_NODE,reserved)) || a->dos_psp!=b->dos_psp ||
           a->entered_order!=b->entered_order || a->created_filetime!=b->created_filetime || wcscmp(a->image,b->image))return FALSE;
    return TRUE;
}
#include "page.inc"

static void accept_snapshot(MONITOR_STATE *s,const Row *rows,ULONG n) {
    ULONG i=0;
    while(i<n && !same_key(&rows[i].key,&s->selected_key))++i;
    s->selected_row=i<n ? i : n ? min(s->selected_row,n-1) : 0;
    const Row *r=n ? rows+s->selected_row : NULL;
    s->selected_key=r ? r->key : (Key){0};
    if(s->confirm_key.category && (!r || !(r->actions&COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE) || !same_key(&r->key,&s->confirm_key)))
        s->confirm_key=(Key){0};
}
static DWORD refresh(MONITOR_STATE *s,Row **rows,ULONG *n) {
    DWORD e=s->client.binding ? 0 : common_base_srv_management_open(&s->client);
    if(!e)e=common_rpc_task_snapshot(&s->client,n,rows);
    if(e)s->confirm_key=(Key){0};
    return e;
}

typedef enum { Idle, Paint, Sample, Quit } Effect;
static Effect move_view(MONITOR_STATE *s,const Row *rows,ULONG n,WORD key) {
    BOOL detail=s->trace_key.category!=0;
    DWORD *x=detail ? &s->trace_offset : &s->horizontal_offset;
    DWORD *y=detail ? &s->trace_first : &s->selected_row;
    DWORD limit=detail ? s->trace_count-min(s->trace_count,MONITOR_MODAL_ROWS) : n?n-1:0;
    if(key==VK_LEFT && *x)--*x;
    else if(key==VK_RIGHT && *x<(detail?s->trace_limit:s->horizontal_limit))++*x;
    else if(key==VK_UP && (detail || n) && *y)--*y;
    else if(key==VK_DOWN && *y<limit)++*y;
    else return Idle;
    if(!detail && n)s->selected_key=rows[*y].key;
    return Paint;
}
static Effect key_event(MONITOR_STATE *s,const Row *rows,ULONG n,WORD key,WCHAR ch) {
    if(s->confirm_key.category){
        if(ch=='Y'||ch=='y')s->action_error=common_rpc_close_management_node(&s->client,&s->confirm_key);
        else if(ch!='N' && ch!='n' && key!=VK_ESCAPE)return Idle;
        s->confirm_key=(Key){0};
        return Sample;
    }
    if(key==VK_ESCAPE){
        if(!s->trace_key.category)return Quit;
        s->trace_key=(Key){0};
        return Sample;
    }
    if(s->trace_key.category || (key!=VK_DELETE && key!=VK_RETURN))return move_view(s,rows,n,key);
    const Row *r=n ? rows+s->selected_row : NULL;
    if(key==VK_DELETE){
        if(!r || r->key.category==COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND || !(r->actions&COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE)){
            if(s->action_error==ERROR_NOT_SUPPORTED)return Idle;
            s->action_error=ERROR_NOT_SUPPORTED;
        }else{
            s->confirm_key=r->key;
            s->confirm_pid=r->process_id;
            s->action_error=0;
        }
        return Paint;
    }
    if(r && r->key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER && r->kind!=COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16 &&
       (r->parent.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND || r->parent.category==COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND)){
        s->trace_key=r->key;
        s->trace_first=s->trace_offset=0;
        return Sample;
    }
    return Idle;
}

typedef struct {
    Row *items;
    WORKER_TRACE_NODE *tasks;
    ULONG count,total,coverage;
    DWORD error;
} Snapshot;
static void release_snapshot(Snapshot *p) {
    MIDL_user_free(p->items);
    MIDL_user_free(p->tasks);
}
static void monitor(HANDLE in,HANDLE out) {
    MONITOR_STATE s={0};
    Snapshot p={0};
    ULONGLONG deadline=0;
    Effect effect=Sample;
    while(effect!=Quit){
        BOOL draw=effect!=Idle;
        if(effect==Sample || GetTickCount64()>=deadline){
            Snapshot next={0};
            DWORD status=refresh(&s,&next.items,&next.count);
            BOOL changed=status!=s.status || !same_rows(p.items,p.count,next.items,next.count);
            if(!status && changed)accept_snapshot(&s,next.items,next.count);
            if(s.trace_key.category)
                next.error=common_rpc_worker_task_trace(&s.client,&s.trace_key,&next.coverage,&next.total,&next.tasks);
            draw=draw || changed || p.error!=next.error || p.coverage!=next.coverage ||
                !same_trace(p.tasks,p.total,next.tasks,next.total);
            release_snapshot(&p);
            p=next;
            s.status=status;
            deadline=GetTickCount64()+1000;
        }
        if(draw)render(out,&s,p.items,p.count,p.tasks,p.total,p.error);
        effect=Idle;
        ULONGLONG now=GetTickCount64();
        DWORD wait=WaitForSingleObject(in,deadline>now ? (DWORD)(deadline-now) : 0);
        if(wait==WAIT_TIMEOUT)continue;
        INPUT_RECORD record;
        DWORD read;
        if(wait!=WAIT_OBJECT_0 || !ReadConsoleInputW(in,&record,1,&read))break;
        if(!read)continue;
        KEY_EVENT_RECORD *k=&record.Event.KeyEvent;
        if(record.EventType==WINDOW_BUFFER_SIZE_EVENT)effect=Paint;
        if(record.EventType==KEY_EVENT && k->bKeyDown)
            effect=key_event(&s,p.items,p.count,k->wVirtualKeyCode,k->uChar.UnicodeChar);
    }
    release_snapshot(&p);
    common_base_srv_management_close(&s.client);
}

int wmain(int argc,WCHAR **argv) {
    if(argc!=1 && (argc!=2 || !common_base_srv_broker_parse_id(argv[1],wcslen(argv[1]),&common_base_srv_broker_run16_id)))return ERROR_INVALID_PARAMETER;
    HANDLE in=GetStdHandle(STD_INPUT_HANDLE),out=GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if(!GetConsoleMode(in,&mode) || !SetConsoleMode(in,mode|ENABLE_WINDOW_INPUT))return GetLastError();
    CONSOLE_SCREEN_BUFFER_INFO saved;
    CONSOLE_CURSOR_INFO cursor;
    BOOL restore=GetConsoleScreenBufferInfo(out,&saved);
    if(restore){
        SMALL_RECT view={0,0,79,24};
        SHORT w=saved.srWindow.Right-saved.srWindow.Left,h=saved.srWindow.Bottom-saved.srWindow.Top;
        if(w>79 || h>24)SetConsoleWindowInfo(out,TRUE,&(SMALL_RECT){0,0,min(w,79),min(h,24)});
        SetConsoleScreenBufferSize(out,(COORD){80,25});
        SetConsoleWindowInfo(out,TRUE,&view);
        SetConsoleCursorPosition(out,(COORD){0});
    }
    BOOL hidden=GetConsoleCursorInfo(out,&cursor) && SetConsoleCursorInfo(out,&(CONSOLE_CURSOR_INFO){cursor.dwSize,FALSE});
    monitor(in,out);
    if(hidden)SetConsoleCursorInfo(out,&cursor);
    if(restore){
        SetConsoleWindowInfo(out,TRUE,&(SMALL_RECT){0});
        SetConsoleScreenBufferSize(out,saved.dwSize);
        SetConsoleWindowInfo(out,TRUE,&saved.srWindow);
        SetConsoleTextAttribute(out,saved.wAttributes);
    }
    return SetConsoleMode(in,mode) ? 0 : GetLastError();
}
