static uint64_t ntmon_exe_ticks(FILETIME time) { return ((uint64_t)time.dwHighDateTime<<32)+time.dwLowDateTime; }
static PCWSTR ntmon_exe_title_of(const DTASKMGR_WORKER *r) {
    if(r->key.category==COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND)return L"";
    if(r->key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND || (r->key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER && r->kind==COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16))return L"-";
    return *r->image?r->image:L"Unknown";
}
static void ntmon_exe_task_line(WCHAR *dst,DWORD size,const ntmon_exe_monitor_state *s,const DTASKMGR_WORKER *r,const FILETIME *now) {
    static const PCWSTR labels[]={L"UNKNOWN",L"IDLE",L"BUSY",L"MISSING",L"CLOSING"};
    WCHAR pid[40]=L"  -",depth[12]=L"-",age[32];
    ULONG type=r->key.category;
    PCWSTR kind=type==COMMON_PROTOCOL_MANAGEMENT_FRONTEND?L"CONSOLE":type==COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND?L"VM":ntmon_exe_monitor_kind(r->kind);
    if(type==COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND)swprintf_s(pid+2,38,L"%lu-%llu",r->process_id,(uint64_t)r->frontend_vm);
    else if(r->process_id)swprintf_s(pid+2,38,L"%lu",r->process_id);
    if(type==COMMON_PROTOCOL_MANAGEMENT_WORKER)swprintf_s(depth,12,L"%lu",r->stack_depth);
    ntmon_exe_monitor_elapsed(r->started_filetime,ntmon_exe_ticks(*now),age);
    swprintf_s(dst,size,L"%c %-12s %-7s %-7s %-10s %-5s %s",ntmon_exe_same_key(&r->key,&s->selected_key)?'>':' ',
        r->depth?pid:pid+2,kind,labels[r->display_state<ARRAYSIZE(labels)?r->display_state:0],age,depth,ntmon_exe_title_of(r));
}
static void ntmon_exe_confirmation_text(WCHAR *dst,DWORD size,const ntmon_exe_monitor_state *s) {
    ULONG type=s->confirm_key.category;
    swprintf_s(dst,size,L"End %s %lu [Y/N]?",type==COMMON_PROTOCOL_MANAGEMENT_GUI_TARGET?L"program":type==COMMON_PROTOCOL_MANAGEMENT_FRONTEND?L"Console":L"worker",s->confirm_pid);
}
/* A ten-column clock grows only beyond 9999 hours. */
static ULONG ntmon_exe_excess(uint64_t value,uint64_t threshold) {
    ULONG n=0;
    for(;value>=threshold;value/=10)++n;
    return n;
}
static ULONG ntmon_exe_clock_extra(uint64_t now,uint64_t start) {
    return start && start<now?ntmon_exe_excess(now-start,360000000000000ULL):0;
}
/* Keep one fill loop across fixed-width rows. MSVC otherwise expands each call. */
static __declspec(noinline) void ntmon_exe_strip(CHAR_INFO *at,ULONG width,WORD attr,PCWSTR text,WCHAR pad) {
    for(ULONG i=0;i<width;i++)at[i]=(CHAR_INFO){{*text?*text++:pad},attr};
}
static void ntmon_exe_frame(CHAR_INFO *at,ULONG width,WORD attr,PCWSTR ends,PCWSTR text) {
    ntmon_exe_strip(at+1,width-2,attr,text?text:L"",text?L' ':L'\u2500');
    at[0]=(CHAR_INFO){{ends[0]},attr};
    at[width-1]=(CHAR_INFO){{ends[1]},attr};
}
typedef CHAR_INFO ntmon_exe_screen[25][80];
static void ntmon_exe_overlay(ntmon_exe_screen page,ntmon_exe_monitor_state *s,const WORKER_TRACE_NODE *nodes,ULONG n,DWORD error,uint64_t now) {
    ntmon_exe_monitor_trace_row order[COMMON_PROTOCOL_TASK_TRACE_MAX_NODES];
    uint32_t count=0;
    if(!error && !ntmon_exe_monitor_trace_order(nodes,n,order,&count))error=ERROR_INVALID_DATA;
    s->trace_count=count;
    ULONG rows=min(count,NTMON_EXE_MONITOR_MODAL_ROWS),top=(18-max(1u,rows))/2;
    s->trace_first=min(s->trace_first,count-rows);
    ULONG width=70;
    for(ULONG i=0;i<count;i++){
        const WORKER_TRACE_NODE *r=nodes+order[i].index;
        ULONG len=32+(ULONG)wcslen(*r->image?r->image:L"<UNKNOWN>")+ntmon_exe_clock_extra(now,r->created_filetime);
        width=max(width,len);
    }
    s->trace_limit=width-70;
    s->trace_offset=min(s->trace_offset,s->trace_limit);
    WCHAR line[512]=L"  ";
    ntmon_exe_frame(page[top++]+3,74,0x71,L"\u250c\u2510",NULL);
    ntmon_exe_frame(page[top++]+3,74,0x71,L"\u2502\u2502",L"  WORKER TASKS");
    ntmon_exe_frame(page[top++]+3,74,0x71,L"\u2502\u2502",L"");
    ntmon_exe_frame(page[top++]+3,74,0x71,L"\u2502\u2502",L"  ID  METHOD   TYPE    ELAPSED    TASK");
    for(ULONG k=s->trace_first;k<s->trace_first+max(1u,rows);k++){
        if(rows)ntmon_exe_monitor_trace_primary(nodes+order[k].index,k+1,now,s->trace_offset,line+2,510);
        else swprintf_s(line,512,error?L"  Unavailable (error %lu).":L"  No known live tasks.",error);
        ntmon_exe_frame(page[top++]+3,74,0x71,L"\u2502\u2502",line);
    }
    ntmon_exe_frame(page[top++]+3,74,0x71,L"\u2502\u2502",L"");
    ntmon_exe_frame(page[top++]+3,74,0x71,L"\u2502\u2502",L"  ESC=Close  UP/DOWN=Scroll  LEFT/RIGHT=Pan");
    ntmon_exe_frame(page[top]+3,74,0x71,L"\u2514\u2518",NULL);
}
static void ntmon_exe_render(HANDLE out,ntmon_exe_monitor_state *s,const DTASKMGR_WORKER *rows,ULONG n,const WORKER_TRACE_NODE *nodes,ULONG m,DWORD error) {
    ntmon_exe_screen page;
    FILETIME time;
    GetSystemTimeAsFileTime(&time);
    uint64_t now=ntmon_exe_ticks(time);
    ULONG width=78,total=0,selected=0;
    for(ULONG i=0;i<n;i++){
        const DTASKMGR_WORKER *r=rows+i;
        if(i && !r->depth)++total;
        if(ntmon_exe_same_key(&s->selected_key,&r->key))selected=total;
        ++total;
        /* VM captions have no image and fit even with a 20-digit VM number. */
        ULONG len=48+(ULONG)wcslen(ntmon_exe_title_of(r))+ntmon_exe_clock_extra(now,r->started_filetime);
        if(r->key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER)len+=ntmon_exe_excess(r->stack_depth,100000);
        width=max(width,len);
    }
    s->horizontal_limit=width-78;
    DWORD x=s->horizontal_offset=min(s->horizontal_offset,s->horizontal_limit);
    s->first_visible=min(min(selected,s->first_visible),total-min(total,19u));
    if(selected>=s->first_visible+19)s->first_visible=selected-18;
    ntmon_exe_strip(page[0],80,0x71,L"",L' ');
    ntmon_exe_strip(page[0]+31,18,0x71,L"NTVDM Task Monitor",L' ');
    ntmon_exe_frame(page[1],80,0x17,L"\u250c\u2510",NULL);
    ntmon_exe_frame(page[2],80,0x17,L"\u2502\u2502",ntmon_exe_scrolled_text(L"  PID          KIND    STATE   ELAPSED    STACK TASK",x));
    ntmon_exe_frame(page[3],80,0x17,L"\u251c\u2191",NULL);
    WCHAR line[512];
    for(ULONG y=4;y<=22;y++)ntmon_exe_frame(page[y],80,0x17,y==22?L"\u2502\u2193":L"\u2502\u2591",L"");
    for(ULONG y=3;y<=22;y++)page[y][79].Attributes=0x70;
    for(ULONG i=0,pos=0;i<n && pos<s->first_visible+19;i++,pos++){
        if(i && !rows[i].depth)++pos;
        ULONG y=pos-s->first_visible;
        if(y>=19)continue;
        ntmon_exe_task_line(line,512,s,rows+i,&time);
        ntmon_exe_strip(page[4+y]+1,78,*line=='>'?0x71:0x17,ntmon_exe_scrolled_text(line,x),L' ');
    }
    if(!n && !s->status)ntmon_exe_strip(page[4]+1,78,0x17,L"  No active tasks.",L' ');
    ntmon_exe_strip(page[4+min(17u,selected-s->first_visible)]+79,1,0,L"",L' ');
    ntmon_exe_frame(page[23],80,0x17,L"\u2502\u2502",L"");
    ntmon_exe_strip(page[23]+1,78,0x70,L"\u2190",L'\u2591');
    page[23][78].Char.UnicodeChar=L'\u2192';
    ntmon_exe_strip(page[23]+2+(s->horizontal_limit?x*75/s->horizontal_limit:0),1,0,L"",L' ');
    if(s->confirm_key.category)ntmon_exe_confirmation_text(line,512,s);
    ntmon_exe_strip(page[24],80,0x3f,s->confirm_key.category?L"":L" UP/DOWN=Select Task DEL=End Task ESC=EXIT",L' ');
    if(s->confirm_key.category)ntmon_exe_strip(page[24]+1,53,0x3f,line,L' ');
    page[24][55].Char.UnicodeChar=L'\u2502';
    if(s->action_error)swprintf_s(line,512,L"Kill failed %lu",s->action_error);
    ntmon_exe_strip(page[24]+57,22,0x3f,s->status?L"BaseSrv not connected":s->action_error?line:L"Ready",L' ');
    if(s->trace_key.category)ntmon_exe_overlay(page,s,nodes,m,error,now);
    SMALL_RECT rect={0,0,79,24};
    WriteConsoleOutputW(out,page[0],(COORD){80,25},(COORD){0},&rect);
}
