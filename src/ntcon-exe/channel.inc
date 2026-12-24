#include <limits.h>
/* Invalid envelopes terminate the stream. Valid requests carry operation errors in the reply. */
static BOOL wire_shape(const console_io_request *q){
    const console_io_state *a=&q->state;
    DWORD op=q->operation,n=q->bytes;
    if(!op || op>CONSOLE_IO_WINDOW_MODAL || n>CONSOLE_IO_MAX_DATA_BYTES || (n && !q->data) ||
       a->input>1 || a->cursor_visible>1 || a->has_clip>1 || a->attribute>USHRT_MAX || a->character>UCHAR_MAX)return FALSE;
    if((op!=CONSOLE_IO_WINDOW_QUERY && op<=CONSOLE_IO_SET_TITLE_A) || op==CONSOLE_IO_PUBLICATION_END){
        const int values[]={a->left,a->top,a->right,a->bottom,a->clip_left,a->clip_top,a->clip_right,a->clip_bottom,
                            a->width,a->height,a->x,a->y};
        for(unsigned i=0;i<ARRAYSIZE(values);++i)if((SHORT)values[i]!=values[i])return FALSE;
    }
    BOOL sized=a->width>0 && a->width<=SHRT_MAX && a->height>0 && a->height<=SHRT_MAX;
    if(op>=CONSOLE_IO_READ_CELLS_A && op<=CONSOLE_IO_WRITE_CELLS_W){
        if(!sized || a->width*a->height>CONSOLE_IO_TILE_BYTES/sizeof(console_io_cell))return FALSE;
        return n==(op<CONSOLE_IO_WRITE_CELLS_A ? 0 : sizeof(console_io_cell)*a->width*a->height);
    }
    switch(op){
    case CONSOLE_IO_WRITE:return TRUE;
    case CONSOLE_IO_READ_INPUT:case CONSOLE_IO_PEEK_INPUT:
        if(a->count>CONSOLE_IO_INPUT_CAPACITY || a->mode>CONSOLE_IO_INPUT_RETURNABLE)return FALSE;
        return !n || (op==CONSOLE_IO_READ_INPUT && a->mode && !(n%sizeof(uint64_t)) &&
                      n/sizeof(uint64_t)<=CONSOLE_IO_INPUT_LIVE_CAPACITY);
    case CONSOLE_IO_PREPEND_KEYS:return n && a->count<=CONSOLE_IO_INPUT_CAPACITY && n==sizeof(console_io_input)*a->count;
    case CONSOLE_IO_VIDEO_BEGIN:return n==sizeof(console_video_description);
    case CONSOLE_IO_VIDEO_DATA:return n>0;
    case CONSOLE_IO_PUBLICATION_END:return a->mode && n==sizeof(console_native_palette);
    case CONSOLE_IO_SET_TITLE_A:case CONSOLE_IO_PUBLISH_TITLE_A:
        return n && n<=(op==CONSOLE_IO_PUBLISH_TITLE_A ? CONSOLE_IO_TITLE_BYTES : CONSOLE_IO_TILE_BYTES) &&
               !q->data[n-1] && !memchr(q->data,0,n-1);
    case CONSOLE_IO_GET_TITLE_A:return !n && a->count<=CONSOLE_IO_TILE_BYTES;
    case CONSOLE_IO_CURRENT_FONT:case CONSOLE_IO_WINDOW_RECT:return !n && a->mode<=1;
    case CONSOLE_IO_WINDOW_MODAL:return !n && a->count && a->mode<=1;
    case CONSOLE_IO_PRESENT_BARRIER:return !n && a->mode;
    case CONSOLE_IO_PUBLICATION_BEGIN:return !n && sized && a->mode==1;
    case CONSOLE_IO_PREPARE_TEXT_REGION:return !n && sized;
    default:return !n && (op<=CONSOLE_IO_SET_TITLE_A || op==CONSOLE_IO_FONT_SIZE || op==CONSOLE_IO_VIDEO_TEXT ||
                           op==CONSOLE_IO_KEYBOARD_LAYOUT || op>=CONSOLE_IO_READ_TEXT_CONFIGURATION);
    }
}
static DWORD stage_native_text(frontend_session *s,const console_io_request *q){
    frontend_grid *g=&s->grid;
    if(!g->candidate)return ERROR_INVALID_STATE;
    const console_io_state *a=&q->state;
    SMALL_RECT view={a->left,a->top,a->right,a->bottom};
    COORD extent=grid_extent(view);
    BOOL pointer=a->clip_left!=-1 || a->clip_top!=-1;
    if(a->mode<=s->video.serial || !a->cursor_size || a->cursor_size>100 ||
       (pointer && (a->clip_left<0 || a->clip_top<0 || a->clip_left>=extent.X || a->clip_top>=extent.Y)))return ERROR_INVALID_DATA;
    if(view.Left<0 || view.Top<0 || extent.X<1 || extent.X>160 || extent.Y<1 || extent.Y>96 ||
       view.Right>g->pending.Right || view.Bottom>g->pending.Bottom)return ERROR_INVALID_PARAMETER;
    console_native_palette palette;
    memcpy(&palette,q->data,sizeof palette);
    for(unsigned i=0;i<ARRAYSIZE(palette.rgb);++i)if(palette.rgb[i]>>24)return ERROR_INVALID_DATA;
    BOOL changed=memcmp(g->config.palette,palette.rgb,sizeof palette)!=0;
    if(changed && g->revision==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
    CONSOLE_CURSOR_INFO cursor={a->cursor_size,a->cursor_visible};
    if(!SetConsoleTextAttribute(g->candidate,(WORD)a->attribute) ||
       !SetConsoleCursorPosition(g->candidate,(COORD){a->x,a->y}) || !SetConsoleCursorInfo(g->candidate,&cursor))return GetLastError();
    if(changed && g->revision)++g->revision;
    memcpy(g->config.palette,palette.rgb,sizeof palette);
    g->pointer=pointer ? 1+a->clip_left+a->clip_top*extent.X : 0;
    g->pending=view;
    return frontend_video_text(&s->video,a->mode);
}
static DWORD apply(frontend_session *s,const console_io_request *q,console_io_reply *r,frontend_base_result *result){
    frontend_grid *g=&s->grid;
    frontend_video *v=&s->video;
    DWORD serial=q->state.mode,at=q->state.count,error;
    BOOL changed;
    switch(q->operation){
    case CONSOLE_IO_SNAPSHOT_BEGIN:case CONSOLE_IO_SNAPSHOT_END:
        if(!s->snapshot && q->operation==CONSOLE_IO_SNAPSHOT_END)return ERROR_INVALID_STATE;
        error=grid_op(s,q,r,&changed);
        s->snapshot=!error && q->operation==CONSOLE_IO_SNAPSHOT_BEGIN;
        return error;
    case CONSOLE_IO_READ_TEXT_CONFIGURATION:
        if(!g->revision)return ERROR_NOT_FOUND;
        if(at>=sizeof g->config || (at && !serial))return ERROR_INVALID_PARAMETER;
        if(serial && serial!=g->revision)return ERROR_RETRY;
        r->state.mode=g->revision;r->state.count=sizeof g->config;
        r->bytes=min(CONSOLE_IO_TILE_BYTES,r->state.count-at);
        memcpy(r->data,(BYTE *)&g->config+at,r->bytes);return 0;
    case CONSOLE_IO_PUBLICATION_BEGIN:
        error=grid_materialize(s);
        return error?error:grid_begin(g,(COORD){q->state.width,q->state.height},FALSE);
    case CONSOLE_IO_PUBLICATION_ABORT:close_page(&g->candidate);return 0;
    case CONSOLE_IO_PUBLICATION_END:
        error=stage_native_text(s,q);
        if(error){close_page(&g->candidate);return error;}
        grid_swap(s);break;
    case CONSOLE_IO_VIDEO_BEGIN:return frontend_video_begin(v,serial,(const void *)q->data);
    case CONSOLE_IO_VIDEO_DATA:
        result->reply=!v->pending || (uint64_t)at+q->bytes>=v->pending_description.bytes;
        error=frontend_video_stage_data(v,serial,at,q->data,q->bytes);
        if(!result->reply)result->terminal_error=error;
        if(error || !v->pending_validated)return error;
        error=grid_stage(s,&v->pending_description,v->pending);
        if(error){frontend_video_abort_pending(v);return error;}
        frontend_video_commit_pending(v);
        g->pointer=0;break;
    case CONSOLE_IO_VIDEO_TEXT:
        error=grid_materialize(s);
        if(error)return error;
        error=frontend_video_text(v,serial);
        if(error)return error;
        break;
    case CONSOLE_IO_PREPEND_KEYS:case CONSOLE_IO_READ_INPUT:case CONSOLE_IO_PEEK_INPUT:return input_op(s,q,r);
    case CONSOLE_IO_GET_TITLE_A:case CONSOLE_IO_SET_TITLE_A:case CONSOLE_IO_PUBLISH_TITLE_A:case CONSOLE_IO_GET_HANDOFF_TITLE_A:
    case CONSOLE_IO_WINDOW_MODAL:case CONSOLE_IO_KEYBOARD_LAYOUT:case CONSOLE_IO_WINDOW_QUERY:return metadata_op(s,q,r);
    default:
        error=grid_op(s,q,r,&changed);
        return error || !changed?error:publish(s);
    }
    /* A committed frame cannot be replayed if projection fails. */
    result->terminal_error=publish(s);
    return result->terminal_error;
}
static DWORD ntcon_dispatch(void *context,const frontend_base_cancel *cancel,const console_io_request *q,
                            console_io_reply *r,frontend_base_result *result){
    frontend_session *s=context;
    DWORD op=q->operation;
    BOOL drain=op==CONSOLE_IO_BARRIER || op==CONSOLE_IO_PRESENT_BARRIER;
    if(!wire_shape(q))return ERROR_INVALID_DATA;
    if(s->snapshot && op!=CONSOLE_IO_SNAPSHOT_END && op!=CONSOLE_IO_READ_TEXT_CONFIGURATION &&
       op!=CONSOLE_IO_GET_HANDOFF_TITLE_A && op!=CONSOLE_IO_READ_CELLS_W && op!=CONSOLE_IO_SCREEN_INFO &&
       op!=CONSOLE_IO_GET_CURSOR_INFO)return ERROR_INVALID_DATA;
    if(s->grid.candidate && !drain && op!=CONSOLE_IO_WRITE_CELLS_W && op!=CONSOLE_IO_PUBLICATION_END &&
       op!=CONSOLE_IO_PUBLICATION_ABORT)return ERROR_INVALID_DATA;
    if(s->video.pending && !s->video.pending_validated && op!=CONSOLE_IO_VIDEO_DATA)return ERROR_INVALID_DATA;
    /* The reader owns the lock from SNAPSHOT_BEGIN through END or disconnect. */
    if(!s->snapshot)EnterCriticalSection(&s->lock);
    BOOL aborted=s->returned || s->fault;
    if(!aborted){
        if(!drain)r->error=apply(s,q,r,result);
        else if(s->grid.candidate)r->error=ERROR_BUSY;
        else if(op==CONSOLE_IO_PRESENT_BARRIER && s->video.published_serial!=q->state.mode)r->error=ERROR_NOT_FOUND;
        else r->error=grid_materialize(s);
    }
    if(!s->snapshot)LeaveCriticalSection(&s->lock);
    if(aborted)return ERROR_OPERATION_ABORTED;
    if(drain && !r->error)r->error=request(s,Drain,cancel);
    r->result=!r->error;
    return 0;
}
static DWORD ntcon_open(void *context,void **io){
    frontend_session *session=((frontend_session_service *)context)->presentation;
    DWORD status=request(session,Attach,NULL);
    if(!status)*io=session;
    return status;
}
static void ntcon_finish(void *context){
    frontend_session *s=context;
    if(!s->snapshot)EnterCriticalSection(&s->lock);
    s->snapshot=s->bound=FALSE;
    DWORD error=grid_materialize(s);
    if(error){
        s->grid.deferred=FALSE;
        InterlockedExchange(&s->fault,error);
        SetEvent(s->stop);
    }
    frontend_video_dispose(&s->video);
    close_page(&s->grid.candidate);close_page(&s->grid.spare);
    s->holds=s->grid.pointer=0;
    input_finish(s);
    SetEvent(s->wake);
    LeaveCriticalSection(&s->lock);
}
static void ntcon_dispose(void *context){
    if(((frontend_session *)context)->bound)ntcon_finish(context);
}
const frontend_base_ops frontend_console_ops={frontend_retire_console,frontend_prepare_requests,ntcon_open,
    ntcon_dispose,NULL,ntcon_dispatch,ntcon_finish};
