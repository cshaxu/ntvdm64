#include <limits.h>
/* Invalid envelopes terminate the stream. Valid requests carry operation errors in the reply. */
static BOOL wire_shape(const console_io_request *q){
    const console_io_state *a=&q->state;
    DWORD op=q->operation,n=q->bytes;
    if(!op || op==7 || op>CONSOLE_IO_WINDOW_MODAL || n>CONSOLE_IO_MAX_DATA_BYTES || (n && !q->data) ||
       a->input>1 || a->cursor_visible>1 || a->attribute>USHRT_MAX || a->character>UCHAR_MAX)return FALSE;
    if((op!=CONSOLE_IO_WINDOW_QUERY && op<=CONSOLE_IO_SET_TITLE_A) || op==CONSOLE_IO_PUBLICATION_END){
        const int values[]={a->left,a->top,a->right,a->bottom,
                            a->width,a->height,a->x,a->y};
        for(unsigned i=0;i<ARRAYSIZE(values);++i)if((SHORT)values[i]!=values[i])return FALSE;
    }
    BOOL sized=a->width>0 && a->width<=SHRT_MAX && a->height>0 && a->height<=SHRT_MAX;
    if(op>=CONSOLE_IO_READ_CELLS_A && op<=CONSOLE_IO_WRITE_CELLS_W){
        if(op==CONSOLE_IO_WRITE_CELLS_A || !sized || a->width*a->height>CONSOLE_IO_TILE_BYTES/sizeof(console_io_cell))return FALSE;
        return n==(op<CONSOLE_IO_WRITE_CELLS_A ? 0 : sizeof(console_io_cell)*a->width*a->height);
    }
    switch(op){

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

    case CONSOLE_IO_WINDOW_MODAL:return !n && a->count && a->mode<=1;
    case CONSOLE_IO_PRESENT_BARRIER:return !n && a->mode;
    case CONSOLE_IO_PUBLICATION_BEGIN:return !n && sized && a->mode==1;
    case CONSOLE_IO_BARRIER:case CONSOLE_IO_WINDOW_QUERY:case CONSOLE_IO_VIDEO_TEXT:
    case CONSOLE_IO_KEYBOARD_LAYOUT:case CONSOLE_IO_READ_TEXT_CONFIGURATION:
    case CONSOLE_IO_SNAPSHOT_BEGIN:case CONSOLE_IO_SNAPSHOT_END:case CONSOLE_IO_PUBLICATION_ABORT:
    case CONSOLE_IO_GET_HANDOFF_TITLE_A:return !n;
    default:return FALSE;
    }
}
/* A releasing native worker sends one complete, ordered snapshot. */
static DWORD handoff(frontend_session *s,const console_io_request *q)
{
    frontend_grid *g=&s->grid;
    const console_io_state *a=&q->state;
    if(q->operation==CONSOLE_IO_PUBLICATION_BEGIN){
        g->extent=(COORD){a->width,a->height};g->received=0;
        g->candidate=malloc((size_t)a->width*a->height*sizeof *g->candidate);
        return g->candidate?0:ERROR_OUTOFMEMORY;
    }
    if(!g->candidate)return ERROR_INVALID_STATE;
    int w=g->extent.X,h=g->extent.Y;
    if(q->operation==CONSOLE_IO_WRITE_CELLS_W){
        if(a->left<0 || a->top<0 || a->right>=w || a->bottom>=h ||
           a->left+a->width!=a->right+1 || a->top+a->height!=a->bottom+1 ||
           (a->height>1 && a->width!=w) || (DWORD)(a->top*w+a->left)!=g->received)return ERROR_INVALID_DATA;
        memcpy(g->candidate+g->received,q->data,q->bytes);
        g->received+=a->width*a->height;
        return 0;
    }
    console_native_palette palette;
    memcpy(&palette,q->data,sizeof palette);
    for(unsigned i=0;i<16;i++)if(palette.rgb[i]>>24)return ERROR_INVALID_DATA;
    if(g->received!=(DWORD)(w*h) || !valid_view(a) || a->width!=w || a->height!=h)return ERROR_INVALID_DATA;
    frontend_video *v=&s->video;
    BOOL changed=v->configuration_serial && memcmp(v->configuration.palette,palette.rgb,sizeof palette);
    if(changed && v->configuration_serial==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
    DWORD error=frontend_video_text(v,a->mode);
    if(error)return error;
    if(changed)++v->configuration_serial;
    memcpy(v->configuration.palette,palette.rgb,sizeof palette);
    free(g->cells);g->cells=g->candidate;g->candidate=NULL;g->deferred=FALSE;
    g->state=*a;g->view=(SMALL_RECT){a->left,a->top,a->right,a->bottom};
    return 0;
}
static DWORD apply(frontend_session *s,const console_io_request *q,console_io_reply *r,frontend_base_result *result){
    frontend_grid *g=&s->grid;
    frontend_video *v=&s->video;
    DWORD serial=q->state.mode,at=q->state.count,error;

    switch(q->operation){
    case CONSOLE_IO_SNAPSHOT_BEGIN:case CONSOLE_IO_SNAPSHOT_END:
        if(!s->snapshot && q->operation==CONSOLE_IO_SNAPSHOT_END)return ERROR_INVALID_STATE;
        error=grid_op(s,q,r);
        s->snapshot=!error && q->operation==CONSOLE_IO_SNAPSHOT_BEGIN;
        return error;
    case CONSOLE_IO_READ_TEXT_CONFIGURATION:return frontend_video_read_config(v,&q->state,r);
    case CONSOLE_IO_PUBLICATION_BEGIN:case CONSOLE_IO_WRITE_CELLS_W:return handoff(s,q);
    case CONSOLE_IO_PUBLICATION_ABORT:free(g->candidate);g->candidate=NULL;return 0;
    case CONSOLE_IO_PUBLICATION_END:
        error=handoff(s,q);
        if(error){free(g->candidate);g->candidate=NULL;return error;}
        break;
    case CONSOLE_IO_VIDEO_BEGIN:return frontend_video_begin(v,serial,(const void *)q->data);
    case CONSOLE_IO_VIDEO_DATA:
        result->reply=!v->pending || (uint64_t)at+q->bytes>=v->pending_description.bytes;
        error=frontend_video_stage_data(v,serial,at,q->data,q->bytes);
        if(!result->reply)result->terminal_error=error;
        if(error || !v->pending_validated)return error;
        error=grid_stage(s,&v->pending_description,v->pending);
        if(error){frontend_video_abort_pending(v);return error;}
        error=frontend_video_commit_pending(v);
        if(error)return error;
        break;
    case CONSOLE_IO_VIDEO_TEXT:
        error=grid_materialize(s);
        if(error)return error;
        error=frontend_video_text(v,serial);
        if(error)return error;
        break;
    case CONSOLE_IO_PREPEND_KEYS:case CONSOLE_IO_READ_INPUT:case CONSOLE_IO_PEEK_INPUT:return input_op(s,q,r);
    case CONSOLE_IO_GET_TITLE_A:case CONSOLE_IO_SET_TITLE_A:case CONSOLE_IO_PUBLISH_TITLE_A:case CONSOLE_IO_GET_HANDOFF_TITLE_A:
    case CONSOLE_IO_WINDOW_MODAL:case CONSOLE_IO_KEYBOARD_LAYOUT:case CONSOLE_IO_WINDOW_QUERY:return metadata_op(s,q,r);
    default:return grid_op(s,q,r);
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
       op!=CONSOLE_IO_GET_HANDOFF_TITLE_A && op!=CONSOLE_IO_READ_CELLS_W && op!=CONSOLE_IO_READ_CELLS_A)return ERROR_INVALID_DATA;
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
        else if(op==CONSOLE_IO_BARRIER)r->error=grid_op(s,q,r);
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
    frontend_video_reset(&s->video);
    free(s->grid.candidate);s->grid.candidate=NULL;
    s->holds=0;
    input_finish(s);
    SetEvent(s->wake);
    LeaveCriticalSection(&s->lock);
}
static void ntcon_dispose(void *context){
    if(((frontend_session *)context)->bound)ntcon_finish(context);
}
const frontend_base_ops frontend_console_ops={frontend_retire_console,frontend_prepare_requests,ntcon_open,
    ntcon_dispose,NULL,ntcon_dispatch,ntcon_finish};
