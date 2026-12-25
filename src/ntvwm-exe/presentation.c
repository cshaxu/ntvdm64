#include "native_publication.h"
#include "console_state.h"

/* A different row count selects a BIOS font. Do not overwrite it with
   glyphs from the previous mode, or fence an earlier VIDEO publication. */
static BOOL ntvwm_exe_use_font(const ntvwm_exe_presentation *p,const ntvwm_exe_native_sample_t *s)
{
    SMALL_RECT view=s->info.srWindow;
    return p->has_handoff_font && p->handoff_rows==view.Bottom-view.Top+1;
}
static DWORD ntvwm_exe_publish(void *context,const void *data,SIZE_T bytes)
{
    ntvwm_exe_presentation *p=context;
    const ntvwm_exe_native_sample_t *s=data;
    BYTE *pixels=NULL;
    compat_console_video_description d;
    DWORD e=0;
    /* An embedded VM with a guest font consumes OEM glyphs. An ordinary
       frontend projects the committed Unicode grid and owns its font. */
    if(p->cells_only && ntvwm_exe_use_font(p,s))e=ntvwm_exe_text_frame_pack(&s->info,&s->cursor,(const CHAR_INFO *)(s+1),
        (DWORD)((bytes-sizeof(*s))/sizeof(CHAR_INFO)),&p->handoff_font,&d,&pixels);
    if(pixels)ntvwm_exe_mouse_compose(s->pointer,&d,pixels);
    if(!e)e=ntvwm_exe_commit_page(p,s,&d,pixels);
    if(pixels)HeapFree(GetProcessHeap(),0,pixels);
    return e;
}
void ntvwm_exe_presentation_close(ntvwm_exe_presentation *p)
{
    if(!p)return;
    compat_console_worker_base_publication_destroy(p->publisher);
    compat_console_ntcon_worker_client_dispose(&p->channel);
    if(p->sample)HeapFree(GetProcessHeap(),0,p->sample);
    if(p->visible)HeapFree(GetProcessHeap(),0,p->visible);
    DeleteCriticalSection(&p->lock);
    HeapFree(GetProcessHeap(),0,p);
}
DWORD ntvwm_exe_presentation_open(HANDLE pipe,HANDLE peer,HANDLE stop,DWORD id,ntvwm_exe_presentation **out)
{
    ntvwm_exe_presentation *p=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*p));
    if(!p)return ERROR_NOT_ENOUGH_MEMORY;
    InitializeCriticalSection(&p->lock);
    DWORD e=compat_console_ntcon_worker_client_init(&p->channel,pipe,peer,stop,id);
    if(!e && !(p->publisher=compat_console_worker_base_publication_create(ntvwm_exe_publish,p,stop)))e=GetLastError();
    if(e)ntvwm_exe_presentation_close(p);
    else *out=p;
    return e;
}
DWORD ntvwm_exe_presentation_input(ntvwm_exe_presentation *p,HANDLE input,DWORD *accepted)
{
    compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_READ_INPUT,.state.count=COMPAT_CONSOLE_IO_INPUT_CAPACITY};
    compat_console_io_reply a;
    INPUT_RECORD batch[2*COMPAT_CONSOLE_IO_INPUT_CAPACITY];
    BOOL geometry=FALSE;
    DWORD n=0;
    *accepted=0;
    EnterCriticalSection(&p->lock);
    DWORD e=ntvwm_exe_presentation_exchange(p,&q,&a);
    if(e)goto done;
    if(a.state.count>q.state.count || a.bytes!=a.state.count*sizeof(compat_console_io_input))e=ERROR_INVALID_DATA;
    for(DWORD i=0;!e && i<a.state.count;i++){
        compat_console_io_input *w=(compat_console_io_input *)a.data+i;
        if(!compat_console_ntcon_worker_decode_input(w,&batch[n])){e=ERROR_INVALID_DATA;break;}
        if(w->type!=COMPAT_CONSOLE_INPUT_FRAME_MOUSE){n++;continue;}
        if(!geometry){
            CONSOLE_SCREEN_BUFFER_INFO info;
            HANDLE h=CreateFileW(L"CONOUT$",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
            if(h==INVALID_HANDLE_VALUE){e=GetLastError();break;}
            if(!GetConsoleScreenBufferInfo(h,&info))e=GetLastError();
            else e=ntvwm_exe_mouse_geometry(&p->mouse,info.srWindow,
                ntvwm_exe_row_height(info.srWindow,p->handoff_rows,p->handoff_font.font_height));
            CloseHandle(h);
            if(e)break;
            geometry=TRUE;
        }
        DWORD count=0;
        e=ntvwm_exe_mouse_input(&p->mouse,&w->event.frame,batch+n,&count);
        n+=count;
    }
    if(!e && n)e=ntvwm_exe_input_write(input,batch,n,accepted);
    if(e)p->channel.failure=e;
done:
    LeaveCriticalSection(&p->lock);
    return e;
}

/* The immutable font belongs to one activation. Only metadata and Unicode
 * cells travel through the replaceable publisher slot. */
static DWORD ntvwm_exe_capture_frame(ntvwm_exe_presentation *p,BOOL snapshot)
{
    ntvwm_exe_capture c={0};
    DWORD e=ntvwm_exe_capture_begin(&c);
    if(e)return e;
    DWORD total=(DWORD)c.info.dwSize.X*c.info.dwSize.Y;
    ntvwm_exe_native_sample_t s={.info=c.info,.cursor=c.cursor,.snapshot=snapshot};
    if(!p->handoff_font.font_height)p->handoff_font.font_height=16;
    e=ntvwm_exe_frame_bounds(&s.info,&s.cursor,total,&p->handoff_font);
    c.viewport=!snapshot && !p->cells_only;
    SMALL_RECT r=c.info.srWindow;
    if(c.viewport)total=(DWORD)(r.Right-r.Left+1)*(r.Bottom-r.Top+1);
    SIZE_T bytes=sizeof(ntvwm_exe_native_sample_t)+total*sizeof(CHAR_INFO);
    ntvwm_exe_mouse mouse=p->mouse;
    if(!e)e=ntvwm_exe_mouse_geometry(&mouse,r,ntvwm_exe_row_height(r,p->handoff_rows,p->handoff_font.font_height));
    s.pointer=ntvwm_exe_pointer_cell(&mouse);
    SetLastError(0);
    s.titled=GetConsoleTitleA(s.title,sizeof(s.title)) || !GetLastError();
    s.title[sizeof(s.title)-1]=0;
    if(p->sample && (snapshot || memcmp(&p->sample->info.dwSize,&c.info.dwSize,sizeof(COORD)) ||
       memcmp(&p->sample->info.srWindow,&r,sizeof r))){
        HeapFree(GetProcessHeap(),0,p->sample);p->sample=NULL;
    }
    const ntvwm_exe_native_sample_t *old=p->sample;
    BOOL changed=!old || old->titled!=s.titled || strcmp(old->title,s.title) ||
        old->cursor.dwSize!=s.cursor.dwSize || old->cursor.bVisible!=s.cursor.bVisible ||
        old->info.wAttributes!=s.info.wAttributes || memcmp(&old->pointer,&s.pointer,sizeof(COORD)) ||
        memcmp(&old->info.dwCursorPosition,&s.info.dwCursorPosition,sizeof(COORD)) ||
        memcmp(old->info.ColorTable,s.info.ColorTable,sizeof(s.info.ColorTable));
    if(!e && !p->sample && !(p->sample=HeapAlloc(GetProcessHeap(),0,bytes)))e=ERROR_NOT_ENOUGH_MEMORY;
    CHAR_INFO scratch[NTVWM_EXE_TRANSFER_CELLS];
    for(DWORD i=0,count;!e && i<total;i+=count){
        CHAR_INFO *dest=(CHAR_INFO *)(p->sample+1)+i;
        e=ntvwm_exe_capture_read(&c,i,changed?dest:scratch,min(total-i,ARRAYSIZE(scratch)),&count);
        if(e)break;
        if(!changed && memcmp(scratch,dest,count*sizeof(*dest))){
            memcpy(dest,scratch,count*sizeof(*dest));changed=TRUE;
        }
    }
    ntvwm_exe_capture_end(&c);
    if(!e && changed){
        memcpy(p->sample,&s,sizeof(s));
        e=compat_console_worker_base_publication_submit(p->publisher,p->sample,bytes,FALSE);
    }
    if(!e)p->mouse=mouse;
    if(e && p->sample){HeapFree(GetProcessHeap(),0,p->sample);p->sample=NULL;}
    return e;
}
DWORD ntvwm_exe_presentation_capture(ntvwm_exe_presentation *p){return ntvwm_exe_capture_frame(p,FALSE);}
static DWORD ntvwm_exe_fetch(ntvwm_exe_presentation *p,DWORD op,compat_console_io_state state,compat_console_io_reply *reply)
{
    compat_console_io_request q={.operation=op,.state=state};
    return ntvwm_exe_presentation_exchange(p,&q,reply);
}
C_ASSERT(sizeof(CHAR_INFO)==sizeof(compat_console_io_cell) &&
    offsetof(CHAR_INFO,Attributes)==offsetof(compat_console_io_cell,attribute));
typedef struct {
    compat_console_io_state screen;
    CHAR_INFO *cells;
    CONSOLE_CURSOR_INFO cursor;
    compat_console_text_configuration config;
    char title[COMPAT_CONSOLE_IO_TITLE_BYTES];
} ntvwm_exe_snapshot_t;
static DWORD ntvwm_exe_read_snapshot(ntvwm_exe_presentation *p,ntvwm_exe_snapshot_t *snap)
{
    compat_console_io_reply a;
    DWORD e;
    compat_console_io_state s=snap->screen;
    if(s.attribute>UINT16_MAX || s.width<1 || s.width>SHRT_MAX || s.height<1 || s.height>SHRT_MAX ||
       s.x<0 || s.x>=s.width || s.y<0 || s.y>=s.height ||
       s.left<0 || s.top<0 || s.left>s.right || s.right>=s.width || s.top>s.bottom || s.bottom>=s.height)
        return ERROR_INVALID_DATA;
    if(!s.cursor_size || s.cursor_size>100 || s.cursor_visible>1 || s.mode>1)return ERROR_INVALID_DATA;
    snap->cursor=(CONSOLE_CURSOR_INFO){s.cursor_size,s.cursor_visible};
    DWORD total=s.width*s.height;
    CHAR_INFO *cells=snap->cells=HeapAlloc(GetProcessHeap(),0,total*sizeof(*cells));
    if(!cells)return ERROR_NOT_ENOUGH_MEMORY;
    for(DWORD i=0,n;i<total;i+=n){
        SMALL_RECT r;
        COORD tile=ntvwm_exe_cell_tile(s.width,i,min(total-i,COMPAT_CONSOLE_IO_TILE_BYTES/sizeof(*cells)),&r);
        n=tile.X*tile.Y;
        e=ntvwm_exe_fetch(p,COMPAT_CONSOLE_IO_READ_CELLS_W,(compat_console_io_state){.width=tile.X,.height=tile.Y,
            .left=r.Left,.right=r.Right,.top=r.Top,.bottom=r.Bottom},&a);
        if(e)return e;
        if(r.Left!=a.state.left || r.Top!=a.state.top || r.Right!=a.state.right || r.Bottom!=a.state.bottom)return ERROR_RETRY;
        if(a.bytes!=n*sizeof(*cells))return ERROR_INVALID_DATA;
        memcpy(cells+i,a.data,a.bytes);
    }
    compat_console_text_configuration *config=&snap->config;
    DWORD revision=0;
    for(DWORD i=0;i<sizeof(*config);i+=a.bytes){
        e=ntvwm_exe_fetch(p,COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION,(compat_console_io_state){.count=i,.mode=revision},&a);
        if(!i && e==ERROR_NOT_FOUND)break;
        if(e)return e;
        if(!a.state.mode || (i && revision!=a.state.mode) || a.state.count!=sizeof(*config) ||
            !a.bytes || a.bytes>sizeof(*config)-i)return ERROR_INVALID_DATA;
        revision=a.state.mode;
        memcpy((BYTE *)config+i,a.data,a.bytes);
    }
    if(revision && (!config->style.font_height || config->style.font_height>32 ||
       config->style.attribute_font_select>1))return ERROR_INVALID_DATA;
    for(int i=0;i<16;i++)if(config->palette[i]>0xffffff)return ERROR_INVALID_DATA;
    e=ntvwm_exe_fetch(p,COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A,(compat_console_io_state){.count=COMPAT_CONSOLE_IO_TITLE_BYTES},&a);
    if(e)return e;
    if(!a.bytes || a.bytes>COMPAT_CONSOLE_IO_TITLE_BYTES || memchr(a.data,0,a.bytes)!=a.data+a.bytes-1)return ERROR_INVALID_DATA;
    memcpy(snap->title,a.data,a.bytes);
    return 0;
}
static DWORD ntvwm_exe_apply_snapshot(ntvwm_exe_presentation *p,HANDLE output,const ntvwm_exe_snapshot_t *snap)
{
    compat_console_io_state s=snap->screen;
    DWORD height=snap->config.style.font_height;
    CONSOLE_SCREEN_BUFFER_INFOEX b={sizeof(b)};
    if(!GetConsoleScreenBufferInfoEx(output,&b))return GetLastError();
    b.dwSize=(COORD){(SHORT)s.width,(SHORT)s.height};
    b.srWindow=(SMALL_RECT){(SHORT)s.left,(SHORT)s.top,(SHORT)s.right,(SHORT)s.bottom};
    b.dwCursorPosition=(COORD){(SHORT)s.x,(SHORT)s.y};b.wAttributes=(WORD)s.attribute;
    if(height)for(int i=0;i<16;i++){
        DWORD rgb=snap->config.palette[i];b.ColorTable[i]=RGB(rgb>>16,rgb>>8,rgb);
    }
    DWORD e=ntvwm_exe_screen_apply(output,&b,&snap->cursor);
    if(!e)e=ntvwm_exe_cells_write(output,0,snap->cells,s.width*s.height);
    if(!e && !SetConsoleTitleA(snap->title))e=GetLastError();
    if(e)return e;
    p->has_handoff_font=height!=0;
    p->handoff_rows=p->cells_only?s.height:0;
    p->handoff_font=snap->config.style;
    if(!height && p->cells_only && s.pointer_y>0 && s.pointer_y<=32)p->handoff_font.font_height=s.pointer_y;
    p->mouse.visible=FALSE;p->mouse.buttons=0;
    return ntvwm_exe_mouse_geometry(&p->mouse,b.srWindow,p->handoff_font.font_height?p->handoff_font.font_height:16);
}
DWORD ntvwm_exe_presentation_begin(ntvwm_exe_presentation *p,HANDLE output)
{
    compat_console_io_reply a;
    compat_console_io_state empty={0};
    DWORD e=compat_console_worker_base_publication_active(p->publisher,FALSE);
    if(e)return e;
    EnterCriticalSection(&p->lock);
    e=ntvwm_exe_fetch(p,COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN,empty,&a);
    if(!e){
        p->cells_only=a.state.mode!=0;
        ntvwm_exe_snapshot_t snap={.screen=a.state};
        e=ntvwm_exe_read_snapshot(p,&snap);
        DWORD end=ntvwm_exe_fetch(p,COMPAT_CONSOLE_IO_SNAPSHOT_END,empty,&a);
        if(!e)e=end;
        if(!e && memcmp(&snap.screen,&a.state,sizeof a.state))e=ERROR_RETRY;
        if(!e)e=ntvwm_exe_apply_snapshot(p,output,&snap);
        if(snap.cells)HeapFree(GetProcessHeap(),0,snap.cells);
        p->committed=(SMALL_RECT){0,0,-1,-1};
    }
    if(!e && p->cells_only)e=ntvwm_exe_fetch(p,COMPAT_CONSOLE_IO_SET_MODE,(compat_console_io_state){.input=1,
        .mode=ENABLE_WINDOW_INPUT|ENABLE_MOUSE_INPUT|ENABLE_EXTENDED_FLAGS},&a);
    if(p->sample){HeapFree(GetProcessHeap(),0,p->sample);p->sample=NULL;}
    p->title_valid=FALSE;
    LeaveCriticalSection(&p->lock);
    return e?e:compat_console_worker_base_publication_active(p->publisher,TRUE);
}
static DWORD ntvwm_exe_return_keys(ntvwm_exe_presentation *p,HANDLE input)
{
    DWORD n,count=0,e=0;
    if(!GetNumberOfConsoleInputEvents(input,&n))return GetLastError();
    if(!n)return 0;
    if(n>SIZE_MAX/sizeof(INPUT_RECORD))return ERROR_ARITHMETIC_OVERFLOW;
    INPUT_RECORD *records=HeapAlloc(GetProcessHeap(),0,(SIZE_T)n*sizeof(*records));
    if(!records)return ERROR_NOT_ENOUGH_MEMORY;
    if(!ReadConsoleInputW(input,records,n,&n))e=GetLastError();
    else for(DWORD i=0;i<n;i++)if(records[i].EventType==KEY_EVENT)records[count++]=records[i];
    while(!e && count){
        DWORD take=min(count,COMPAT_CONSOLE_IO_INPUT_CAPACITY);
        compat_console_io_reply a;
        count-=take;
        e=compat_console_ntcon_worker_prepend_keys(&p->channel,records+count,take,&a);
        if(!e && (!a.result || a.state.count!=take))e=a.error?a.error:ERROR_WRITE_FAULT;
    }
    HeapFree(GetProcessHeap(),0,records);
    return e;
}
static DWORD ntvwm_exe_finish(ntvwm_exe_presentation *p,BOOL release)
{
    DWORD e=compat_console_worker_base_publication_active(p->publisher,FALSE);
    if(e)return e;
    HANDLE input=GetStdHandle(STD_INPUT_HANDLE);
    if(release && p->mouse.ready){
        INPUT_RECORD batch[2];DWORD n,written;
        e=ntvwm_exe_mouse_input(&p->mouse,&(compat_console_frame_mouse_input){.action=CONSOLE_MOUSE_LEAVE},batch,&n);
        if(!e && n)e=ntvwm_exe_input_write(input,batch,n,&written);
    }
    if(!e)for(int i=0;i<8;i++){
        e=ntvwm_exe_capture_frame(p,release && !p->cells_only);
        if(e!=ERROR_RETRY)break;
    }
    if(!e && release)e=ntvwm_exe_return_keys(p,input);
    if(!e){
        BOOL frame=release && (!p->cells_only || ntvwm_exe_use_font(p,p->sample));
        compat_console_io_reply reply;
        e=ntvwm_exe_fetch(p,frame?COMPAT_CONSOLE_IO_PRESENT_BARRIER:COMPAT_CONSOLE_IO_BARRIER,
            (compat_console_io_state){.mode=frame?p->channel.video_serial:0},&reply);
    }
    if(!release){
        DWORD resume=compat_console_worker_base_publication_active(p->publisher,TRUE);
        if(!e)e=resume;
    }
    return e;
}
DWORD ntvwm_exe_presentation_flush(ntvwm_exe_presentation *p){return ntvwm_exe_finish(p,FALSE);}
DWORD ntvwm_exe_presentation_end(ntvwm_exe_presentation *p){return ntvwm_exe_finish(p,TRUE);}
