#include <limits.h>
/* Invalid envelopes terminate the stream. Valid requests carry operation errors in the reply. */
static BOOL wire_shape(const console_io_request *q){
    const console_io_state *a=&q->state;
    DWORD op=q->operation,n=q->bytes;
    if(n>CONSOLE_IO_MAX_DATA_BYTES || (n && !q->data) ||
       a->input>1 || a->cursor_visible>1 || a->attribute>USHRT_MAX || a->character>UCHAR_MAX)return FALSE;
    if(op<=CONSOLE_IO_SET_TITLE_A){
        const int values[]={a->left,a->top,a->right,a->bottom,
                            a->width,a->height,a->x,a->y};
        for(unsigned i=0;i<ARRAYSIZE(values);++i)if((SHORT)values[i]!=values[i])return FALSE;
    }
    if(op==CONSOLE_IO_READ_CELLS_W)
        return !n && a->width>0 && a->height>0 && a->width*a->height<=CONSOLE_IO_TILE_BYTES/sizeof(console_io_cell);
    switch(op){
    case CONSOLE_IO_READ_INPUT:return !n && !a->mode && a->count<=CONSOLE_IO_INPUT_CAPACITY;
    case CONSOLE_IO_PREPEND_KEYS:return n && a->count<=CONSOLE_IO_INPUT_CAPACITY && n==sizeof(console_io_input)*a->count;
    case CONSOLE_IO_VIDEO_BEGIN:return n==sizeof(console_video_description);
    case CONSOLE_IO_VIDEO_DATA:return n>0;
    case CONSOLE_IO_SET_TITLE_A:case CONSOLE_IO_PUBLISH_TITLE_A:
        return n && n<=(op==CONSOLE_IO_PUBLISH_TITLE_A ? CONSOLE_IO_TITLE_BYTES : CONSOLE_IO_TILE_BYTES) &&
               !q->data[n-1] && !memchr(q->data,0,n-1);
    case CONSOLE_IO_GET_TITLE_A:return !n && a->count<=CONSOLE_IO_TILE_BYTES;
    case CONSOLE_IO_WINDOW_MODAL:return !n && a->count && a->mode<=1;
    case CONSOLE_IO_PRESENT_BARRIER:return !n && a->mode;
    case CONSOLE_IO_BARRIER:case CONSOLE_IO_DOS_SNAPSHOT:case CONSOLE_IO_VIDEO_TEXT:
    case CONSOLE_IO_READ_TEXT_CONFIGURATION:
    case CONSOLE_IO_SNAPSHOT_BEGIN:case CONSOLE_IO_SNAPSHOT_END:case CONSOLE_IO_PUBLICATION_ABORT:
    case CONSOLE_IO_GET_HANDOFF_TITLE_A:return !n;
    default:return FALSE;
    }
}
/* Native release commits the same staged payload as a visible update.
   Transfer the allocation to the handoff grid only after all checks pass. */
static DWORD handoff(frontend_session *s,const console_io_state *a)
{
    frontend_video *v=&s->video;
    const console_video_description *d=&v->pending_description;
    if(!valid_view(a) || (DWORD)a->width!=d->width || (DWORD)a->height!=d->height)return ERROR_INVALID_DATA;
    BOOL changed=v->configuration_serial && memcmp(v->configuration.palette,d->palette,sizeof v->configuration.palette);
    if(changed && v->configuration_serial==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
    DWORD error=frontend_video_commit_pending(v);
    if(error)return error;
    if(changed)++v->configuration_serial;
    memcpy(v->configuration.palette,v->description.palette,sizeof v->configuration.palette);
    frontend_grid *g=&s->grid;
    free(g->cells);g->cells=(CHAR_INFO *)v->pixels;v->pixels=NULL;
    g->state=*a;g->state.count=0;g->view=(SMALL_RECT){a->left,a->top,a->right,a->bottom};
    g->deferred=FALSE;
    return 0;
}
static DWORD apply(frontend_session *s,const console_io_request *q,console_io_reply *r,frontend_base_result *result){
    frontend_video *v=&s->video;
    DWORD serial=q->state.mode,at=q->state.count,error;
    switch(q->operation){
    case CONSOLE_IO_READ_TEXT_CONFIGURATION:return frontend_video_read_config(v,&q->state,r);
    case CONSOLE_IO_PUBLICATION_ABORT:frontend_video_abort_pending(v);return 0;
    case CONSOLE_IO_VIDEO_BEGIN:return frontend_video_begin(v,serial,(const void *)q->data);
    case CONSOLE_IO_VIDEO_DATA:
        result->reply=!v->pending || (uint64_t)at+q->bytes>=v->pending_description.bytes;
        error=frontend_video_stage_data(v,serial,at,q->data,q->bytes);
        if(!result->reply)result->terminal_error=error;
        if(error || !v->pending_validated)return error;
        if(v->pending_description.kind==CONSOLE_VIDEO_SNAPSHOT)error=handoff(s,&q->state);
        else if(!(error=grid_stage(s,&v->pending_description,v->pending)))error=frontend_video_commit_pending(v);
        if(error){frontend_video_abort_pending(v);return error;}
        break;
    case CONSOLE_IO_VIDEO_TEXT:
        error=grid_materialize(s);
        if(error)return error;
        error=frontend_video_text(v,serial);
        if(error)return error;
        break;
    case CONSOLE_IO_PREPEND_KEYS:case CONSOLE_IO_READ_INPUT:return input_op(s,q,r);
    case CONSOLE_IO_GET_TITLE_A:case CONSOLE_IO_SET_TITLE_A:case CONSOLE_IO_PUBLISH_TITLE_A:case CONSOLE_IO_GET_HANDOFF_TITLE_A:
    case CONSOLE_IO_WINDOW_MODAL:return metadata_op(s,q,r);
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
       op!=CONSOLE_IO_GET_HANDOFF_TITLE_A && op!=CONSOLE_IO_READ_CELLS_W)return ERROR_INVALID_DATA;
    if(s->video.pending && !drain && op!=CONSOLE_IO_VIDEO_DATA && op!=CONSOLE_IO_PUBLICATION_ABORT)return ERROR_INVALID_DATA;
    /* The reader owns the lock from SNAPSHOT_BEGIN through END or disconnect. */
    if(!s->snapshot)EnterCriticalSection(&s->lock);
    BOOL aborted=s->returned || s->fault;
    if(!aborted){
        if(!drain)r->error=apply(s,q,r,result);
        else if(s->video.pending)r->error=ERROR_BUSY;
        else if(op==CONSOLE_IO_PRESENT_BARRIER && s->video.published_serial!=q->state.mode)r->error=ERROR_NOT_FOUND;
        else if(op==CONSOLE_IO_BARRIER)r->error=grid_op(s,q,r);
    }
    if(!s->snapshot)LeaveCriticalSection(&s->lock);
    if(aborted)return ERROR_OPERATION_ABORTED;
    if(drain && !r->error)r->error=request(s,Drain,cancel);
    r->result=!r->error;
    return 0;
}
static DWORD ntcon_open(void *context){return request(context,Attach,NULL);}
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
    if(s->holds){s->holds=0;s->changes|=Modal;}
    input_finish(s);
    SetEvent(s->wake);
    LeaveCriticalSection(&s->lock);
}
const frontend_base_ops frontend_console_ops={frontend_retire_console,frontend_prepare_requests,
    ntcon_open,ntcon_dispatch,ntcon_finish};
