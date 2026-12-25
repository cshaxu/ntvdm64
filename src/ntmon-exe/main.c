#include <stdio.h>
#include <stddef.h>
#include "common/base-srv/management_client_interface.h"
#include "common/protocol/management_interface.h"
#include "trace_view.h"

enum { NTMON_EXE_MONITOR_MODAL_ROWS=10 };
typedef DTASKMGR_WORKER ntmon_exe_row_t;
typedef DTASKMGR_KEY ntmon_exe_key_t;
typedef struct {
    common_rpc_management client;
    ntmon_exe_key_t selected_key,confirm_key,trace_key;
    DWORD selected_row,first_visible,horizontal_offset,horizontal_limit;
    DWORD trace_first,trace_count,trace_offset,trace_limit;
    DWORD confirm_pid,status,action_error;
} ntmon_exe_monitor_state;

/* Only the packed scalar prefixes are comparable. Exclude reserved fields and string tails. */
C_ASSERT(sizeof(ntmon_exe_key_t)==24 && offsetof(ntmon_exe_row_t,image)==88 && offsetof(WORKER_TRACE_NODE,reserved)==44);
static BOOL ntmon_exe_same_key(const ntmon_exe_key_t *a,const ntmon_exe_key_t *b){return !memcmp(a,b,sizeof(ntmon_exe_key_t));}
static BOOL ntmon_exe_same_rows(const ntmon_exe_row_t *a,ULONG n,const ntmon_exe_row_t *b,ULONG m) {
    if(n!=m)return FALSE;
    for(;n;--n,++a,++b)
        if(memcmp(a,b,offsetof(ntmon_exe_row_t,image)) || a->frontend_vm!=b->frontend_vm || wcscmp(a->image,b->image))return FALSE;
    return TRUE;
}
static BOOL ntmon_exe_same_trace(const WORKER_TRACE_NODE *a,ULONG n,const WORKER_TRACE_NODE *b,ULONG m) {
    if(n!=m)return FALSE;
    for(;n;--n,++a,++b)
        if(memcmp(a,b,offsetof(WORKER_TRACE_NODE,reserved)) || a->dos_psp!=b->dos_psp ||
           a->entered_order!=b->entered_order || a->created_filetime!=b->created_filetime || wcscmp(a->image,b->image))return FALSE;
    return TRUE;
}
#include "page.inc"

static void ntmon_exe_accept_snapshot(ntmon_exe_monitor_state *s,const ntmon_exe_row_t *rows,ULONG n) {
    ULONG i=0;
    while(i<n && !ntmon_exe_same_key(&rows[i].key,&s->selected_key))++i;
    s->selected_row=i<n ? i : n ? min(s->selected_row,n-1) : 0;
    const ntmon_exe_row_t *r=n ? rows+s->selected_row : NULL;
    s->selected_key=r ? r->key : (ntmon_exe_key_t){0};
    if(s->confirm_key.category && (!r || !(r->actions&COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE) || !ntmon_exe_same_key(&r->key,&s->confirm_key)))
        s->confirm_key=(ntmon_exe_key_t){0};
}
static DWORD ntmon_exe_refresh(ntmon_exe_monitor_state *s,ntmon_exe_row_t **rows,ULONG *n) {
    DWORD e=s->client.binding ? 0 : common_base_srv_management_open(&s->client);
    if(!e)e=common_rpc_task_snapshot(&s->client,n,rows);
    if(e)s->confirm_key=(ntmon_exe_key_t){0};
    return e;
}

typedef enum { NTMON_EXE_STATE_IDLE, NTMON_EXE_STATE_PAINT, NTMON_EXE_SAMPLE_T, NTMON_EXE_STATE_QUIT } ntmon_exe_state_effect;
static ntmon_exe_state_effect ntmon_exe_move_view(ntmon_exe_monitor_state *s,const ntmon_exe_row_t *rows,ULONG n,WORD key) {
    BOOL detail=s->trace_key.category!=0;
    DWORD *x=detail ? &s->trace_offset : &s->horizontal_offset;
    DWORD *y=detail ? &s->trace_first : &s->selected_row;
    DWORD limit=detail ? s->trace_count-min(s->trace_count,NTMON_EXE_MONITOR_MODAL_ROWS) : n?n-1:0;
    if(key==VK_LEFT && *x)--*x;
    else if(key==VK_RIGHT && *x<(detail?s->trace_limit:s->horizontal_limit))++*x;
    else if(key==VK_UP && (detail || n) && *y)--*y;
    else if(key==VK_DOWN && *y<limit)++*y;
    else return NTMON_EXE_STATE_IDLE;
    if(!detail && n)s->selected_key=rows[*y].key;
    return NTMON_EXE_STATE_PAINT;
}
static ntmon_exe_state_effect ntmon_exe_key_event(ntmon_exe_monitor_state *s,const ntmon_exe_row_t *rows,ULONG n,WORD key,WCHAR ch) {
    if(s->confirm_key.category){
        if(ch=='Y'||ch=='y')s->action_error=common_rpc_close_management_node(&s->client,&s->confirm_key);
        else if(ch!='N' && ch!='n' && key!=VK_ESCAPE)return NTMON_EXE_STATE_IDLE;
        s->confirm_key=(ntmon_exe_key_t){0};
        return NTMON_EXE_SAMPLE_T;
    }
    if(key==VK_ESCAPE){
        if(!s->trace_key.category)return NTMON_EXE_STATE_QUIT;
        s->trace_key=(ntmon_exe_key_t){0};
        return NTMON_EXE_SAMPLE_T;
    }
    if(s->trace_key.category || (key!=VK_DELETE && key!=VK_RETURN))return ntmon_exe_move_view(s,rows,n,key);
    const ntmon_exe_row_t *r=n ? rows+s->selected_row : NULL;
    if(key==VK_DELETE){
        if(!r || r->key.category==COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND || !(r->actions&COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE)){
            if(s->action_error==ERROR_NOT_SUPPORTED)return NTMON_EXE_STATE_IDLE;
            s->action_error=ERROR_NOT_SUPPORTED;
        }else{
            s->confirm_key=r->key;
            s->confirm_pid=r->process_id;
            s->action_error=0;
        }
        return NTMON_EXE_STATE_PAINT;
    }
    if(r && r->key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER && r->kind!=COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16 &&
       (r->parent.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND || r->parent.category==COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND)){
        s->trace_key=r->key;
        s->trace_first=s->trace_offset=0;
        return NTMON_EXE_SAMPLE_T;
    }
    return NTMON_EXE_STATE_IDLE;
}

typedef struct {
    ntmon_exe_row_t *items;
    WORKER_TRACE_NODE *tasks;
    ULONG count,total,coverage;
    DWORD error;
} ntmon_exe_snapshot_t;
static void ntmon_exe_release_snapshot(ntmon_exe_snapshot_t *p) {
    MIDL_user_free(p->items);
    MIDL_user_free(p->tasks);
}
static void ntmon_exe_monitor(HANDLE in,HANDLE out) {
    ntmon_exe_monitor_state s={0};
    ntmon_exe_snapshot_t p={0};
    ULONGLONG deadline=0;
    ntmon_exe_state_effect effect=NTMON_EXE_SAMPLE_T;
    while(effect!=NTMON_EXE_STATE_QUIT){
        BOOL draw=effect!=NTMON_EXE_STATE_IDLE;
        if(effect==NTMON_EXE_SAMPLE_T || GetTickCount64()>=deadline){
            ntmon_exe_snapshot_t next={0};
            DWORD status=ntmon_exe_refresh(&s,&next.items,&next.count);
            BOOL changed=status!=s.status || !ntmon_exe_same_rows(p.items,p.count,next.items,next.count);
            if(!status && changed)ntmon_exe_accept_snapshot(&s,next.items,next.count);
            if(s.trace_key.category)
                next.error=common_rpc_worker_task_trace(&s.client,&s.trace_key,&next.coverage,&next.total,&next.tasks);
            draw=draw || changed || p.error!=next.error || p.coverage!=next.coverage ||
                !ntmon_exe_same_trace(p.tasks,p.total,next.tasks,next.total);
            ntmon_exe_release_snapshot(&p);
            p=next;
            s.status=status;
            deadline=GetTickCount64()+1000;
        }
        if(draw)ntmon_exe_render(out,&s,p.items,p.count,p.tasks,p.total,p.error);
        effect=NTMON_EXE_STATE_IDLE;
        ULONGLONG now=GetTickCount64();
        DWORD wait=WaitForSingleObject(in,deadline>now ? (DWORD)(deadline-now) : 0);
        if(wait==WAIT_TIMEOUT)continue;
        INPUT_RECORD record;
        DWORD read;
        if(wait!=WAIT_OBJECT_0 || !ReadConsoleInputW(in,&record,1,&read))break;
        if(!read)continue;
        KEY_EVENT_RECORD *k=&record.Event.KeyEvent;
        if(record.EventType==WINDOW_BUFFER_SIZE_EVENT)effect=NTMON_EXE_STATE_PAINT;
        if(record.EventType==KEY_EVENT && k->bKeyDown)
            effect=ntmon_exe_key_event(&s,p.items,p.count,k->wVirtualKeyCode,k->uChar.UnicodeChar);
    }
    ntmon_exe_release_snapshot(&p);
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
    ntmon_exe_monitor(in,out);
    if(hidden)SetConsoleCursorInfo(out,&cursor);
    if(restore){
        SetConsoleWindowInfo(out,TRUE,&(SMALL_RECT){0});
        SetConsoleScreenBufferSize(out,saved.dwSize);
        SetConsoleWindowInfo(out,TRUE,&saved.srWindow);
        SetConsoleTextAttribute(out,saved.wAttributes);
    }
    return SetConsoleMode(in,mode) ? 0 : GetLastError();
}
