/* Only the view belongs to NTMON. All actions use keys from NTSRV. */
#include <windows.h>
#include <stdio.h>
#include <rpc.h>
#include <stdlib.h>
#include "common/base_srv/scope.h"
#include "lib-win32/rpc/local_binding.h"
#include "common/rpc/management.h"
#include "common/protocol/management.h"
#include "trace_view.h"

enum {
    MONITOR_COLUMNS=80, MONITOR_ROWS=25, MONITOR_INTERIOR=78,
    MONITOR_BODY_TOP=4, MONITOR_BODY_ROWS=19, MONITOR_SCROLL_ROW=23,
    MONITOR_MODAL_WIDTH=74, MONITOR_MODAL_ROWS=10, MONITOR_SAMPLE_MS=1000,
    MONITOR_NORMAL_ATTRIBUTE=0x17, MONITOR_ACCENT_ATTRIBUTE=0x17,
    MONITOR_SELECTED_ATTRIBUTE=0x71, MONITOR_TAB_ATTRIBUTE=0x71,
    MONITOR_STATUS_ATTRIBUTE=0x3f, MONITOR_SCROLL_ATTRIBUTE=0x70, MONITOR_THUMB_ATTRIBUTE=0
};

typedef struct {
    common_rpc_management client;
    DTASKMGR_KEY selected_key,confirm_key,trace_key;
    ULONG trace_first,trace_count,trace_offset,trace_limit;
    ULONG confirm_pid,selected_row,rendered_rows,first_visible;
    DWORD status,action_error,horizontal_offset,horizontal_limit;
    CONSOLE_CURSOR_INFO cursor;
    CONSOLE_SCREEN_BUFFER_INFO console;
    BOOL cursor_saved,console_saved;
} MONITOR_STATE;

static BOOL same_key(const DTASKMGR_KEY *a,const DTASKMGR_KEY *b)
{
    return a->instance==b->instance && a->category==b->category &&
        a->generation==b->generation && a->object==b->object;
}
static uint64_t ticks(FILETIME t){return ((uint64_t)t.dwHighDateTime<<32)|t.dwLowDateTime;}
static void task_line(WCHAR *line,DWORD capacity,const MONITOR_STATE *s,
    const DTASKMGR_WORKER *item,const FILETIME *now)
{
    static const PCWSTR states[]={L"UNKNOWN",L"IDLE",L"BUSY",L"MISSING",L"CLOSING"};
    ULONG category=item->key.category;
    BOOL vm=category==MANAGEMENT_VM_FRONTEND;
    WCHAR elapsed[32],pid[44]=L"  ",stack[16]=L"-";
    monitor_elapsed(item->started_filetime,ticks(*now),elapsed);
    if(vm)swprintf_s(pid+2,42,L"%lu-%llu",item->process_id,(unsigned long long)item->frontend_vm);
    else if(item->process_id)swprintf_s(pid+2,42,L"%lu",item->process_id);
    else pid[2]=L'-';
    if(category==MANAGEMENT_WORKER)swprintf_s(stack,ARRAYSIZE(stack),L"%lu",item->stack_depth);
    PCWSTR kind=vm ? L"VM" : category==MANAGEMENT_FRONTEND ? L"CONSOLE" : monitor_kind(item->kind);
    PCWSTR image=vm ? L"" : category==MANAGEMENT_FRONTEND ||
        (category==MANAGEMENT_WORKER && item->kind==MANAGEMENT_KIND_WIN16) ? L"-" :
        item->image[0] ? item->image : L"Unknown";
    swprintf_s(line,capacity,L"%c %-12s %-7s %-7s %-10s %-5s %s",
        same_key(&item->key,&s->selected_key) ? L'>' : L' ',item->depth ? pid : pid+2,kind,
        states[item->display_state<ARRAYSIZE(states) ? item->display_state : 0],elapsed,stack,image);
}

typedef CHAR_INFO page[MONITOR_ROWS][MONITOR_COLUMNS];
static void band(CHAR_INFO *dst,unsigned width,WORD color,PCWSTR text,WCHAR fill)
{
    for(unsigned x=0;x<width;x++) {
        dst[x].Char.UnicodeChar=*text ? *text++ : fill;
        dst[x].Attributes=color;
    }
}
static void border(CHAR_INFO *row,unsigned width,WORD color,WCHAR left,WCHAR right,PCWSTR text)
{
    band(row,width,color,L"",text ? L' ' : L'\x2500');
    if(text)band(row+1,width-2,color,text,L' ');
    row[0].Char.UnicodeChar=left;
    row[width-1].Char.UnicodeChar=right;
}
static void modal(CHAR_INFO *row,PCWSTR text)
{
    border(row+3,MONITOR_MODAL_WIDTH,MONITOR_SELECTED_ATTRIBUTE,L'\x2502',L'\x2502',text);
}
static void details(page p,MONITOR_STATE *s,const WORKER_TRACE_NODE *nodes,ULONG count,DWORD error,uint64_t now)
{
    monitor_trace_row order[TASK_TRACE_MAX_NODES];
    uint32_t visible=0;
    WCHAR line[640]=L"  ";
    if(!error && !monitor_trace_order(nodes,count,order,&visible))error=ERROR_INVALID_DATA;
    s->trace_count=visible;
    s->trace_first=min(s->trace_first,visible-min(visible,MONITOR_MODAL_ROWS));
    s->trace_limit=0;
    for(ULONG i=0;i<visible;i++) {
        monitor_trace_primary(nodes+order[i].index,i+1,now,0,line+2,ARRAYSIZE(line)-2);
        ULONG n=(ULONG)wcslen(line+2);
        if(n>MONITOR_MODAL_WIDTH-4)s->trace_limit=max(s->trace_limit,n-(MONITOR_MODAL_WIDTH-4));
    }
    s->trace_offset=min(s->trace_offset,s->trace_limit);
    ULONG shown=min(visible,MONITOR_MODAL_ROWS);
    ULONG y=(MONITOR_ROWS-7-max(1u,shown))/2;
    border(p[y++]+3,MONITOR_MODAL_WIDTH,MONITOR_SELECTED_ATTRIBUTE,L'\x250c',L'\x2510',NULL);
    modal(p[y++],L"  WORKER TASKS");
    modal(p[y++],L"");
    modal(p[y++],L"  ID  METHOD   TYPE    ELAPSED    TASK");
    if(!shown) {
        swprintf_s(line,ARRAYSIZE(line),error ? L"  Unavailable (error %lu)." : L"  No known live tasks.",error);
        modal(p[y++],line);
    }
    for(ULONG i=s->trace_first;i<s->trace_first+shown;i++) {
        monitor_trace_primary(nodes+order[i].index,i+1,now,s->trace_offset,line+2,ARRAYSIZE(line)-2);
        modal(p[y++],line);
    }
    modal(p[y++],L"");
    modal(p[y++],L"  ESC=Close  UP/DOWN=Scroll  LEFT/RIGHT=Pan");
    border(p[y]+3,MONITOR_MODAL_WIDTH,MONITOR_SELECTED_ATTRIBUTE,L'\x2514',L'\x2518',NULL);
}
static void confirmation_text(WCHAR *line,DWORD capacity,const MONITOR_STATE *s)
{
    PCWSTR what=s->confirm_key.category==MANAGEMENT_FRONTEND ? L"Console" :
        s->confirm_key.category==MANAGEMENT_GUI_TARGET ? L"program" : L"worker";
    swprintf_s(line,capacity,L"End %s %lu [Y/N]?",what,s->confirm_pid);
}
static void render(HANDLE output,MONITOR_STATE *s,const DTASKMGR_WORKER *items,ULONG count,
    const WORKER_TRACE_NODE *trace,ULONG nodes,DWORD error)
{
    page p;
    FILETIME now;
    WCHAR line[512];
    ULONG total=0,selected=0,position=0;
    GetSystemTimeAsFileTime(&now);
    s->horizontal_limit=0;
    for(ULONG i=0;i<count;i++) {
        if(i && !items[i].depth)++total;
        if(same_key(&items[i].key,&s->selected_key))selected=total;
        ++total;
        task_line(line,ARRAYSIZE(line),s,items+i,&now);
        DWORD width=(DWORD)wcslen(line);
        if(width>MONITOR_INTERIOR)s->horizontal_limit=max(s->horizontal_limit,width-MONITOR_INTERIOR);
    }
    DWORD x=s->horizontal_offset=min(s->horizontal_offset,s->horizontal_limit);
    s->first_visible=min(s->first_visible,total-min(total,MONITOR_BODY_ROWS));
    if(selected<s->first_visible)s->first_visible=selected;
    if(selected-s->first_visible>=MONITOR_BODY_ROWS)s->first_visible=selected-MONITOR_BODY_ROWS+1;
    band(p[0],80,MONITOR_TAB_ATTRIBUTE,L"",L' ');
    band(p[0]+31,18,MONITOR_TAB_ATTRIBUTE,L"NTVDM Task Monitor",L' ');
    border(p[1],80,MONITOR_NORMAL_ATTRIBUTE,L'\x250c',L'\x2510',NULL);
    swprintf_s(line,ARRAYSIZE(line),L"  %-12s %-7s %-7s %-10s %-5s %s",
        L"PID",L"KIND",L"STATE",L"ELAPSED",L"STACK",L"TASK");
    border(p[2],80,MONITOR_NORMAL_ATTRIBUTE,L'\x2502',L'\x2502',scrolled_text(line,x));
    border(p[3],80,MONITOR_NORMAL_ATTRIBUTE,L'\x251c',L'\x2524',NULL);
    band(p[3]+79,1,MONITOR_SCROLL_ATTRIBUTE,L"\x2191",0);
    for(ULONG y=4;y<23;y++) {
        border(p[y],80,MONITOR_NORMAL_ATTRIBUTE,L'\x2502',L'\x2502',L"");
        band(p[y]+79,1,MONITOR_SCROLL_ATTRIBUTE,y==22 ? L"\x2193" : L"\x2591",0);
    }
    for(ULONG i=0;i<count;i++,position++) {
        if(i && !items[i].depth)++position;
        if(position<s->first_visible)continue;
        ULONG y=MONITOR_BODY_TOP+position-s->first_visible;
        if(y>=MONITOR_SCROLL_ROW)break;
        task_line(line,ARRAYSIZE(line),s,items+i,&now);
        band(p[y]+1,78,same_key(&items[i].key,&s->selected_key) ? MONITOR_SELECTED_ATTRIBUTE :
            MONITOR_NORMAL_ATTRIBUTE,scrolled_text(line,x),L' ');
    }
    if(!count && !s->status)band(p[4]+1,78,MONITOR_NORMAL_ATTRIBUTE,L"  No active tasks.",L' ');
    band(p[4+min(17u,selected-s->first_visible)]+79,1,MONITOR_THUMB_ATTRIBUTE,L" ",0);
    border(p[23],80,MONITOR_NORMAL_ATTRIBUTE,L'\x2502',L'\x2502',L"");
    band(p[23]+1,78,MONITOR_SCROLL_ATTRIBUTE,L"\x2190",L'\x2591');
    p[23][78].Char.UnicodeChar=L'\x2192';
    DWORD thumb=s->horizontal_limit ? (DWORD)((uint64_t)x*75/s->horizontal_limit) : 0;
    band(p[23]+2+thumb,1,MONITOR_THUMB_ATTRIBUTE,L" ",0);
    if(s->confirm_key.category)confirmation_text(line,ARRAYSIZE(line),s);
    band(p[24],80,MONITOR_STATUS_ATTRIBUTE,L"",L' ');
    band(p[24]+1,53,MONITOR_STATUS_ATTRIBUTE,s->confirm_key.category ? line :
        L"UP/DOWN=Select Task DEL=End Task ESC=EXIT",L' ');
    p[24][55].Char.UnicodeChar=L'\x2502';
    if(s->action_error)swprintf_s(line,ARRAYSIZE(line),L"Kill failed %lu",s->action_error);
    band(p[24]+57,22,MONITOR_STATUS_ATTRIBUTE,s->status ? L"BaseSrv not connected" :
        s->action_error ? line : L"Ready",L' ');
    if(s->trace_key.category)details(p,s,trace,nodes,error,ticks(now));
    SMALL_RECT area={0,0,79,24};
    WriteConsoleOutputW(output,p[0],(COORD){80,25},(COORD){0},&area);
    s->rendered_rows=MONITOR_ROWS;
}
static BOOL bind_basesrv(MONITOR_STATE *state)
{
    broker_rpc_scope scope;
    RPC_STATUS rpc;
    if (!broker_rpc_capture_scope(&scope)) return FALSE;
    rpc=common_rpc_bind_local(scope.endpoint,&state->client.binding);
    if (rpc!=RPC_S_OK) { SetLastError(rpc); return FALSE; }
    /* A system_handle must be a real, duplicable client handle.  The BaseSrv
     * peer check compares its server-side PID with the authenticated RPC
     * caller.  This is deliberately the same shape as monitor_rpc_test,
     * rather than the process pseudo-handle. */
    state->client.process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,
        FALSE,GetCurrentProcessId());
    if (!state->client.process) { DWORD error=GetLastError(); RpcBindingFree(&state->client.binding); SetLastError(error); return FALSE; }
    return TRUE;
}
static void configure_presentation(HANDLE output,MONITOR_STATE *state)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD target={MONITOR_COLUMNS,MONITOR_ROWS};
    SMALL_RECT window={0,0,MONITOR_COLUMNS-1,MONITOR_ROWS-1};
    if (!GetConsoleScreenBufferInfo(output,&info)) return;
    state->console=info;state->console_saved=TRUE;
    SHORT w=info.srWindow.Right-info.srWindow.Left,h=info.srWindow.Bottom-info.srWindow.Top;
    if(w>=MONITOR_COLUMNS || h>=MONITOR_ROWS) {
        SMALL_RECT smaller={0,0,min(w,79),min(h,24)};
        SetConsoleWindowInfo(output,TRUE,&smaller);
    }
    (void)SetConsoleScreenBufferSize(output,target);
    (void)SetConsoleWindowInfo(output,TRUE,&window);
    (void)SetConsoleCursorPosition(output,(COORD){0,0});
}
static void restore_presentation(HANDLE output,const MONITOR_STATE *state)
{
    if (!state->console_saved) return;
    (void)SetConsoleWindowInfo(output,TRUE,&(SMALL_RECT){0,0,0,0});
    (void)SetConsoleScreenBufferSize(output,state->console.dwSize);
    (void)SetConsoleWindowInfo(output,TRUE,&state->console.srWindow);
    (void)SetConsoleTextAttribute(output,state->console.wAttributes);
}
static void clear_confirmation(MONITOR_STATE *state)
{
    state->confirm_pid=0;
    ZeroMemory(&state->confirm_key,sizeof(state->confirm_key));
}

static void accept_snapshot(MONITOR_STATE *state,const DTASKMGR_WORKER *items,ULONG count)
{
    ULONG index;
    for(index=0;index<count;++index)
        if(same_key(&items[index].key,&state->selected_key))break;
    if(index==count) {
        /* A removed row selects its next neighbour, or the preceding last
         * row. Reordering a live node never changes selection by identity. */
        index=count ? (state->selected_row<count ? state->selected_row : count-1) : 0;
        if(count)state->selected_key=items[index].key;
        else ZeroMemory(&state->selected_key,sizeof(state->selected_key));
    }
    state->selected_row=index;
    if(state->confirm_key.category) {
        for(index=0;index<count;++index)
            if(same_key(&items[index].key,&state->confirm_key) &&
                (items[index].actions&MANAGEMENT_CAN_CLOSE))break;
        if(index==count)clear_confirmation(state);
    }
}
static DWORD refresh(MONITOR_STATE *state,DTASKMGR_WORKER **items,ULONG *count)
{
    DWORD error;
    if (!state->client.binding && !bind_basesrv(state)) {
        error=GetLastError();
        *items=NULL;*count=0;
    } else {
        error=common_rpc_task_snapshot(&state->client,count,items);
    }
    if (error) {
        /* With no authoritative snapshot, a queued kill cannot remain valid. */
        clear_confirmation(state);
        return error;
    }
    /* NTSRV excludes transient GUI carriers. Keep genuine unassociated text
     * workers visible rather than guessing their role from native bitness. */
    accept_snapshot(state,*items,*count);
    return ERROR_SUCCESS;
}
static DWORD close_selected_node(MONITOR_STATE *state)
{
    if (!state->confirm_key.category) return ERROR_NOT_FOUND;
    return common_rpc_close_management_node(&state->client,&state->confirm_key);
}
static void navigate_trace(MONITOR_STATE *state,WORD key)
{
    if(key==VK_ESCAPE)ZeroMemory(&state->trace_key,sizeof(state->trace_key));
    else if(key==VK_UP && state->trace_first)--state->trace_first;
    else if(key==VK_DOWN && state->trace_first+MONITOR_MODAL_ROWS<state->trace_count)++state->trace_first;
    else if(key==VK_LEFT && state->trace_offset)--state->trace_offset;
    else if(key==VK_RIGHT && state->trace_offset<state->trace_limit)++state->trace_offset;
}
/* One production dispatch path, also exercised by the Console fixture. TRUE
 * means exit; no-op/readonly rows cannot fall through to a worker close. */
static BOOL handle_key(MONITOR_STATE *state,const DTASKMGR_WORKER *items,
    ULONG count,WORD key,WCHAR character)
{
    if(state->trace_key.category) {
        navigate_trace(state,key);
        return FALSE;
    }
    if(state->confirm_key.category) {
        if(character==L'n' || character==L'N' || key==VK_ESCAPE)clear_confirmation(state);
        else if(character==L'y' || character==L'Y') {
            state->action_error=close_selected_node(state);
            clear_confirmation(state);
        }
        return FALSE;
    }
    if(key==VK_ESCAPE)return TRUE;
    accept_snapshot(state,items,count);
    if(key==VK_UP && state->selected_row)--state->selected_row;
    if(key==VK_DOWN && state->selected_row+1<count)++state->selected_row;
    if(count)state->selected_key=items[state->selected_row].key;
    if(key==VK_LEFT && state->horizontal_offset)--state->horizontal_offset;
    if(key==VK_RIGHT && state->horizontal_offset<state->horizontal_limit)++state->horizontal_offset;
    if(key==VK_DELETE) {
        state->action_error=ERROR_NOT_SUPPORTED;
        if(count && items[state->selected_row].key.category!=MANAGEMENT_VM_FRONTEND &&
            (items[state->selected_row].actions&MANAGEMENT_CAN_CLOSE)) {
            state->confirm_key=items[state->selected_row].key;
            state->confirm_pid=items[state->selected_row].process_id;
            state->action_error=ERROR_SUCCESS;
        }
    }
    if(key==VK_RETURN && count && state->selected_key.category==MANAGEMENT_WORKER &&
        (items[state->selected_row].parent.category==MANAGEMENT_FRONTEND ||
         items[state->selected_row].parent.category==MANAGEMENT_VM_FRONTEND) &&
        items[state->selected_row].kind!=MANAGEMENT_KIND_WIN16) {
        state->trace_key=state->selected_key;state->trace_first=0;state->trace_offset=0;
    }
    return FALSE;
}
/* Compare copied semantic fields, never RPC padding, allocation addresses or
 * the current clock. Elapsed labels update only when another change redraws. */
static BOOL same_rows(const DTASKMGR_WORKER *a,ULONG ac,const DTASKMGR_WORKER *b,ULONG bc)
{
    if(ac!=bc)return FALSE;
    for(ULONG i=0;i<ac;++i,++a,++b)
        if(!same_key(&a->key,&b->key) || !same_key(&a->parent,&b->parent) ||
           a->depth!=b->depth || a->display_state!=b->display_state || a->actions!=b->actions ||
           a->process_id!=b->process_id || a->kind!=b->kind || a->state!=b->state ||
           a->started_filetime!=b->started_filetime || a->task!=b->task ||
           a->stack_depth!=b->stack_depth || a->frontend_vm!=b->frontend_vm ||
           wcscmp(a->image,b->image))return FALSE;
    return TRUE;
}
static BOOL same_trace(const WORKER_TRACE_NODE *a,ULONG ac,const WORKER_TRACE_NODE *b,ULONG bc)
{
    if(ac!=bc)return FALSE;
    for(ULONG i=0;i<ac;++i,++a,++b)
        if(a->node!=b->node || a->parent!=b->parent || a->relation!=b->relation ||
           a->source!=b->source || a->kind!=b->kind || a->state!=b->state ||
           a->process_id!=b->process_id || a->task!=b->task || a->flags!=b->flags ||
           a->dos_psp!=b->dos_psp || a->entered_order!=b->entered_order ||
           a->created_filetime!=b->created_filetime || wcscmp(a->image,b->image))return FALSE;
    return TRUE;
}
static BOOL same_view(const MONITOR_STATE *a,const MONITOR_STATE *b)
{
    return same_key(&a->selected_key,&b->selected_key) && same_key(&a->confirm_key,&b->confirm_key) &&
        same_key(&a->trace_key,&b->trace_key) && a->status==b->status && a->action_error==b->action_error &&
        a->confirm_pid==b->confirm_pid && a->first_visible==b->first_visible &&
        a->horizontal_offset==b->horizontal_offset && a->trace_first==b->trace_first &&
        a->trace_offset==b->trace_offset;
}
int wmain(int argc,WCHAR **argv)
{
    if(argc>1 && (argc!=2 || !broker_parse_id(argv[1],wcslen(argv[1]),&broker_run16_id)))return ERROR_INVALID_PARAMETER;
    MONITOR_STATE state,painted={0};
    DTASKMGR_WORKER *items=NULL;WORKER_TRACE_NODE *nodes=NULL;
    ULONG count=0,node_count=0,coverage=0;DWORD trace_error=0;
    BOOL redraw=TRUE,sample=TRUE,quit=FALSE;
    ULONGLONG next_sample=0;
    HANDLE input=GetStdHandle(STD_INPUT_HANDLE),output=GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    ZeroMemory(&state,sizeof(state));
    if (!GetConsoleMode(input,&mode) || !SetConsoleMode(input,mode|ENABLE_WINDOW_INPUT)) return (int)GetLastError();
    configure_presentation(output,&state);
    if (GetConsoleCursorInfo(output,&state.cursor)) {
        CONSOLE_CURSOR_INFO hidden=state.cursor;
        hidden.bVisible=FALSE;
        state.cursor_saved=SetConsoleCursorInfo(output,&hidden);
    }
    while(!quit) {
        DWORD wait;ULONGLONG now=GetTickCount64();
        if(sample || now>=next_sample) {
            DTASKMGR_WORKER *fresh=NULL;WORKER_TRACE_NODE *trace=NULL;
            ULONG fresh_count=0,trace_count=0,new_coverage=0;DWORD error=0;
            state.status=refresh(&state,&fresh,&fresh_count);
            if(state.trace_key.category) {
                error=common_rpc_worker_task_trace(&state.client,&state.trace_key,&new_coverage,&trace_count,&trace);
            }
            redraw|=!same_rows(items,count,fresh,fresh_count) ||
                !same_trace(nodes,node_count,trace,trace_count) || trace_error!=error || coverage!=new_coverage;
            if(items)MIDL_user_free(items);if(nodes)MIDL_user_free(nodes);
            items=fresh;count=fresh_count;nodes=trace;node_count=trace_count;
            trace_error=error;coverage=new_coverage;
            next_sample=GetTickCount64()+MONITOR_SAMPLE_MS;sample=FALSE;
        }
        if(redraw || !same_view(&painted,&state)) {
            render(output,&state,items,count,nodes,node_count,trace_error);
            painted=state;redraw=FALSE;
        }
        now=GetTickCount64();
        wait=WaitForSingleObject(input,now>=next_sample ? 0 : (DWORD)(next_sample-now));
        if (wait==WAIT_OBJECT_0) {
            INPUT_RECORD record; DWORD read=0;
            if(!ReadConsoleInputW(input,&record,1,&read)){quit=TRUE;continue;}
            if(read && record.EventType==WINDOW_BUFFER_SIZE_EVENT)redraw=TRUE;
            if (read && record.EventType==KEY_EVENT && record.Event.KeyEvent.bKeyDown) {
                WORD key=record.Event.KeyEvent.wVirtualKeyCode;
                DTASKMGR_KEY old_trace=state.trace_key;
                BOOL confirming=state.confirm_key.category!=0;
                quit=handle_key(&state,items,count,key,record.Event.KeyEvent.uChar.UnicodeChar);
                /* A newly opened detail or completed management action needs
                 * a fresh observation immediately; ordinary navigation does not. */
                sample=!same_key(&old_trace,&state.trace_key) || (confirming && !state.confirm_key.category);
            }
        } else if(wait!=WAIT_TIMEOUT)break;
    }
    if(items)MIDL_user_free(items);if(nodes)MIDL_user_free(nodes);
    if (state.client.binding) RpcBindingFree(&state.client.binding);
    if (state.client.process) CloseHandle(state.client.process);
    if (state.cursor_saved) (void)SetConsoleCursorInfo(output,&state.cursor);
    restore_presentation(output,&state);
    if (!SetConsoleMode(input,mode)) return (int)GetLastError();
    return 0;
}
