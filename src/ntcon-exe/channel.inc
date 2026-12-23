/* Reader-owned state is embedded in the session. The service serializes replacement. */
static BOOL wire_shape(const console_io_request *q)
{
    const console_io_state *a=&q->state;
    DWORD op=q->operation,n=q->bytes;
    if(n>CONSOLE_IO_MAX_DATA_BYTES || (n && !q->data) || a->input>1 || a->has_clip>1 ||
       a->cursor_visible>1 || a->character>UCHAR_MAX || a->attribute>USHRT_MAX)return FALSE;
    if(op<=CONSOLE_IO_SET_TITLE_A && op!=CONSOLE_IO_WINDOW_QUERY){
        int32_t coord[]={a->x,a->y,a->width,a->height,a->left,a->right,a->top,a->bottom,
            a->clip_left,a->clip_top,a->clip_right,a->clip_bottom};
        for(unsigned i=0;i<ARRAYSIZE(coord);i++)if(coord[i]!=(SHORT)coord[i])return FALSE;
    }
    switch(op){
    case CONSOLE_IO_WRITE:return TRUE;
    case CONSOLE_IO_READ_CELLS_A:case CONSOLE_IO_READ_CELLS_W:
    case CONSOLE_IO_WRITE_CELLS_A:case CONSOLE_IO_WRITE_CELLS_W:{
        if(a->width<1 || a->height<1 || a->width>SHRT_MAX || a->height>SHRT_MAX)return FALSE;
        DWORD cells=a->width*a->height;
        return cells<=CONSOLE_IO_TILE_BYTES/sizeof(console_io_cell) &&
            n==(op>=CONSOLE_IO_WRITE_CELLS_A?cells*sizeof(console_io_cell):0);
    }
    case CONSOLE_IO_READ_INPUT:case CONSOLE_IO_PEEK_INPUT:
        return a->count<=CONSOLE_IO_INPUT_CAPACITY && a->mode<=CONSOLE_IO_INPUT_RETURNABLE &&
            (!n || (op==CONSOLE_IO_READ_INPUT && a->mode && n%sizeof(uint64_t)==0 &&
                    n<=CONSOLE_IO_INPUT_LIVE_CAPACITY*sizeof(uint64_t)));
    case CONSOLE_IO_PREPEND_KEYS:
        return a->count && a->count<=CONSOLE_IO_INPUT_CAPACITY && n==a->count*sizeof(console_io_input);
    case CONSOLE_IO_PUBLICATION_END:return n==16*sizeof(uint32_t) && a->mode;
    case CONSOLE_IO_VIDEO_BEGIN:return n==sizeof(console_video_description);
    case CONSOLE_IO_VIDEO_DATA:return n!=0;
    case CONSOLE_IO_SET_TITLE_A:case CONSOLE_IO_PUBLISH_TITLE_A:
        return n && n<=(op==CONSOLE_IO_SET_TITLE_A?CONSOLE_IO_TILE_BYTES:CONSOLE_IO_TITLE_BYTES) &&
            memchr(q->data,0,n)==q->data+n-1;
    case CONSOLE_IO_GET_TITLE_A:return !n && a->count<=CONSOLE_IO_TILE_BYTES;
    case CONSOLE_IO_CURRENT_FONT:case CONSOLE_IO_WINDOW_RECT:return !n && a->mode<=1;
    case CONSOLE_IO_GET_MODE:case CONSOLE_IO_SET_MODE:case CONSOLE_IO_CODE_PAGE:return !n && a->input<=1;
    case CONSOLE_IO_WINDOW_MODAL:return !n && a->mode<=1 && a->count;
    case CONSOLE_IO_PRESENT_BARRIER:return !n && a->mode;
    case CONSOLE_IO_PREPARE_TEXT_REGION:
        return !n && a->width>0 && a->width<=SHRT_MAX && a->height>0 && a->height<=SHRT_MAX;
    default:return !n && ((op>=CONSOLE_IO_WRITE && op<=CONSOLE_IO_SET_TITLE_A) ||
        op==CONSOLE_IO_FONT_SIZE || op==CONSOLE_IO_VIDEO_TEXT || op==CONSOLE_IO_KEYBOARD_LAYOUT ||
        (op>=CONSOLE_IO_READ_TEXT_CONFIGURATION && op<=CONSOLE_IO_WINDOW_MODAL));
    }
}

static void discard(frontend_session *s)
{
    frontend_video_abort_pending(&s->video);
    if(s->batch)grid_abort(s);
    s->batch=FALSE;
}

/* Stage without disturbing the published grid. All fallible conversion precedes swap.
 * Projecting an already committed revision must never trigger a retry. */
static DWORD commit(frontend_session *s,const console_io_request *q,frontend_base_result *result)
{
    frontend_video *v=&s->video;
    frontend_grid *g=&s->grid;
    if(s->batch){
        const console_io_state *a=&q->state;
        COORD n=grid_extent(g->pending);
        BOOL hidden=a->x==-1 && a->y==-1;
        if(v->pending || a->mode<=v->serial ||
           (!hidden && (a->x<0 || a->x>=n.X || a->y<0 || a->y>=n.Y)))return ERROR_INVALID_DATA;
        const uint32_t *palette=(const uint32_t *)q->data;
        for(unsigned i=0;i<16;i++)if(palette[i]>0xffffff)return ERROR_INVALID_DATA;
        if(memcmp(g->config.palette,palette,sizeof(g->config.palette))){
            if(g->revision==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
            memcpy(g->config.palette,palette,sizeof(g->config.palette));
            if(g->revision)++g->revision;
        }
        g->pointer=hidden?0:1+a->y*n.X+a->x;
        g->grid_only=TRUE;
        frontend_video_text(v,a->mode);
    }else{
        if(!v->pending_validated)return ERROR_INVALID_DATA;
        DWORD error=grid_stage(s,&v->pending_description,v->pending);
        if(error)return error;
        frontend_video_commit_pending(v);
        g->pointer=0;
    }
    grid_swap(s);
    s->batch=FALSE;
    result->terminal_error=publish(s);
    return result->terminal_error;
}

static DWORD apply(frontend_session *s,const console_io_request *q,console_io_reply *r,
                   frontend_base_result *result)
{
    frontend_video *v=&s->video;
    DWORD id=q->state.mode,offset=q->state.count,error;
    switch(q->operation){
    case CONSOLE_IO_SNAPSHOT_BEGIN:
        if(s->snapshot || s->batch || v->pending)return ERROR_BUSY;
        s->snapshot=TRUE;return 0;
    case CONSOLE_IO_SNAPSHOT_END:
        if(!s->snapshot)return ERROR_INVALID_STATE;
        s->snapshot=FALSE;return 0;
    case CONSOLE_IO_PUBLICATION_BEGIN:
        if(s->snapshot || s->batch || v->pending)return ERROR_BUSY;
        error=grid_begin(s);
        s->batch=!error;return error;
    case CONSOLE_IO_PUBLICATION_ABORT:discard(s);return 0;
    case CONSOLE_IO_PUBLICATION_END:return s->batch?commit(s,q,result):ERROR_INVALID_STATE;
    case CONSOLE_IO_VIDEO_BEGIN:
        return frontend_video_begin(v,id,(const console_video_description *)q->data);
    case CONSOLE_IO_VIDEO_DATA:
        result->reply=!v->pending || offset>=v->pending_description.bytes ||
            q->bytes>=v->pending_description.bytes-offset;
        error=frontend_video_stage_data(v,id,offset,q->data,q->bytes);
        if(error && !result->reply)result->terminal_error=error;
        if(error)return error;
        if(!v->pending_validated)return 0;
        error=commit(s,q,result);
        if(error)frontend_video_abort_pending(v);
        return error;
    case CONSOLE_IO_VIDEO_TEXT:
        if(s->batch)return ERROR_BUSY;
        error=frontend_video_text(v,id);if(!error)s->grid.grid_only=TRUE;
        if(error)return error;
        result->terminal_error=publish(s);
        return result->terminal_error;
    case CONSOLE_IO_READ_TEXT_CONFIGURATION:
        if(!s->grid.revision)return ERROR_NOT_FOUND;
        if(offset>=sizeof s->grid.config || (offset && !id))return ERROR_INVALID_PARAMETER;
        if(id && id!=s->grid.revision)return ERROR_RETRY;
        r->state.mode=s->grid.revision;
        r->state.count=sizeof s->grid.config;
        r->bytes=min(CONSOLE_IO_TILE_BYTES,r->state.count-offset);
        memcpy(r->data,(BYTE *)&s->grid.config+offset,r->bytes);return 0;
    case CONSOLE_IO_READ_INPUT:case CONSOLE_IO_PEEK_INPUT:case CONSOLE_IO_PREPEND_KEYS:
        return input_op(s,q,r);
    case CONSOLE_IO_WINDOW_QUERY:case CONSOLE_IO_WINDOW_MODAL:case CONSOLE_IO_KEYBOARD_LAYOUT:
    case CONSOLE_IO_GET_TITLE_A:case CONSOLE_IO_GET_HANDOFF_TITLE_A:
    case CONSOLE_IO_SET_TITLE_A:case CONSOLE_IO_PUBLISH_TITLE_A:return metadata_op(s,q,r);
    default:return grid_op(s,q,r);
    }
}

static DWORD ntcon_dispatch(void *context,const frontend_base_cancel *cancel,
    const console_io_request *q,console_io_reply *r,frontend_base_result *result)
{
    frontend_session *s=context;
    DWORD op=q->operation;
    if(!wire_shape(q) || (s->video.pending && !s->video.pending_validated && op!=CONSOLE_IO_VIDEO_DATA))
        return ERROR_INVALID_DATA;
    if(s->snapshot && op!=CONSOLE_IO_SCREEN_INFO && op!=CONSOLE_IO_GET_CURSOR_INFO &&
       op!=CONSOLE_IO_READ_CELLS_W && op!=CONSOLE_IO_READ_TEXT_CONFIGURATION &&
       op!=CONSOLE_IO_GET_HANDOFF_TITLE_A && op!=CONSOLE_IO_SNAPSHOT_END)return ERROR_INVALID_DATA;
    if(s->batch && (op==CONSOLE_IO_VIDEO_BEGIN || op==CONSOLE_IO_PREPARE_TEXT_REGION || op==CONSOLE_IO_SNAPSHOT_BEGIN ||
       op==CONSOLE_IO_READ_INPUT || op==CONSOLE_IO_PEEK_INPUT))return ERROR_INVALID_DATA;
    if(!s->snapshot)EnterCriticalSection(&s->lock);
    DWORD error;
    if(s->returned || s->fault){
        if(!s->snapshot)LeaveCriticalSection(&s->lock);
        return ERROR_OPERATION_ABORTED;
    }
    if(q->operation==CONSOLE_IO_BARRIER || q->operation==CONSOLE_IO_PRESENT_BARRIER){
        DWORD serial=q->operation==CONSOLE_IO_BARRIER?0:q->state.mode;
        error=s->batch || s->snapshot || s->video.pending ? ERROR_BUSY :
            serial && serial!=s->video.published_serial ? ERROR_NOT_FOUND : 0;
        if(!s->snapshot)LeaveCriticalSection(&s->lock);
        if(!error)error=drain(s,serial,cancel);
    }else{
        error=apply(s,q,r,result);
        if(!s->snapshot)LeaveCriticalSection(&s->lock);
    }
    r->error=error;r->result=!error;
    return 0;
}

static void ntcon_finish(void *context)
{
    frontend_session *s=context;
    if(!s->snapshot)EnterCriticalSection(&s->lock);
    s->snapshot=s->bound=FALSE;
    discard(s);
    frontend_video_dispose(&s->video);
    s->grid.grid_only=TRUE;
    s->grid.pointer=s->holds=0;
    input_finish(s);
    SetEvent(s->wake);
    LeaveCriticalSection(&s->lock);
}

static DWORD ntcon_open(void *context,void **io)
{
    frontend_session *s=((frontend_session_service *)context)->presentation;
    DWORD error=request(s,Attach,NULL);
    if(!error)*io=s;
    return error;
}
static void ntcon_dispose(void *io)
{
    /* A failed attach RPC or reader creation skips the reader's finish. */
    frontend_session *s=io;
    if(s->bound)ntcon_finish(s);
}
const frontend_base_ops frontend_console_ops={
    frontend_retire_console,frontend_prepare_requests,ntcon_open,ntcon_dispose,
    NULL,ntcon_dispatch,ntcon_finish
};
