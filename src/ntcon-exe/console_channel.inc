#include <limits.h>
/* Invalid envelopes terminate the stream. Valid requests carry operation errors in the reply. */
static BOOL ntcon_exe_wire_shape(const compat_console_io_request *q){
    const compat_console_io_state *a=&q->state;
    DWORD op=q->operation,n=q->bytes;
    if(n>COMPAT_CONSOLE_IO_MAX_DATA_BYTES || (n && !q->data) ||
       a->input>1 || a->cursor_visible>1 || a->attribute>USHRT_MAX || a->character>UCHAR_MAX)return FALSE;
    if(op<=COMPAT_CONSOLE_IO_SET_TITLE_A){
        const int values[]={a->left,a->top,a->right,a->bottom,
                            a->width,a->height,a->x,a->y};
        for(unsigned i=0;i<ARRAYSIZE(values);++i)if((SHORT)values[i]!=values[i])return FALSE;
    }
    if(op==COMPAT_CONSOLE_IO_READ_CELLS_W)
        return !n && a->width>0 && a->height>0 && a->width*a->height<=COMPAT_CONSOLE_IO_TILE_BYTES/sizeof(compat_console_io_cell);
    switch(op){
    case COMPAT_CONSOLE_IO_READ_INPUT:return !n && !a->mode && a->count<=COMPAT_CONSOLE_IO_INPUT_CAPACITY;
    case COMPAT_CONSOLE_IO_PREPEND_KEYS:return n && a->count<=COMPAT_CONSOLE_IO_INPUT_CAPACITY && n==sizeof(compat_console_io_input)*a->count;
    case COMPAT_CONSOLE_IO_VIDEO_BEGIN:return n==sizeof(compat_console_video_description);
    case COMPAT_CONSOLE_IO_VIDEO_DATA:return n>0;
    case COMPAT_CONSOLE_IO_SET_TITLE_A:case COMPAT_CONSOLE_IO_PUBLISH_TITLE_A:
        return n && n<=(op==COMPAT_CONSOLE_IO_PUBLISH_TITLE_A ? COMPAT_CONSOLE_IO_TITLE_BYTES : COMPAT_CONSOLE_IO_TILE_BYTES) &&
               !q->data[n-1] && !memchr(q->data,0,n-1);
    case COMPAT_CONSOLE_IO_GET_TITLE_A:return !n && a->count<=COMPAT_CONSOLE_IO_TILE_BYTES;
    case COMPAT_CONSOLE_IO_WINDOW_MODAL:return !n && a->count && a->mode<=1;
    case COMPAT_CONSOLE_IO_PRESENT_BARRIER:return !n && a->mode;
    case COMPAT_CONSOLE_IO_BARRIER:case COMPAT_CONSOLE_IO_DOS_SNAPSHOT:case COMPAT_CONSOLE_IO_VIDEO_TEXT:
    case COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION:
    case COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN:case COMPAT_CONSOLE_IO_SNAPSHOT_END:case COMPAT_CONSOLE_IO_PUBLICATION_ABORT:
    case COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A:return !n;
    default:return FALSE;
    }
}
/* Native release commits the same staged payload as a visible update.
   Transfer the allocation to the handoff grid only after all checks pass. */
static DWORD ntcon_exe_handoff(ntcon_exe_frontend_session *s,const compat_console_io_state *a)
{
    compat_console_frontend_video *v=&s->video;
    const compat_console_video_description *d=&v->pending_description;
    if(!ntcon_exe_valid_view(a) || (DWORD)a->width!=d->width || (DWORD)a->height!=d->height)return ERROR_INVALID_DATA;
    BOOL changed=v->configuration_serial && memcmp(v->configuration.palette,d->palette,sizeof v->configuration.palette);
    if(changed && v->configuration_serial==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
    DWORD error=compat_console_frontend_video_commit_pending(v);
    if(error)return error;
    if(changed)++v->configuration_serial;
    memcpy(v->configuration.palette,v->description.palette,sizeof v->configuration.palette);
    ntcon_exe_frontend_grid *g=&s->grid;
    free(g->cells);g->cells=(CHAR_INFO *)v->pixels;v->pixels=NULL;
    g->state=*a;g->state.count=0;g->view=(SMALL_RECT){a->left,a->top,a->right,a->bottom};
    g->deferred=FALSE;
    return 0;
}
static DWORD ntcon_exe_apply(ntcon_exe_frontend_session *s,const compat_console_io_request *q,compat_console_io_reply *r,frontend_base_result *result){
    compat_console_frontend_video *v=&s->video;
    DWORD serial=q->state.mode,at=q->state.count,error;
    switch(q->operation){
    case COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION:return compat_console_frontend_video_read_config(v,&q->state,r);
    case COMPAT_CONSOLE_IO_PUBLICATION_ABORT:compat_console_frontend_video_abort_pending(v);return 0;
    case COMPAT_CONSOLE_IO_VIDEO_BEGIN:return compat_console_frontend_video_begin(v,serial,(const void *)q->data);
    case COMPAT_CONSOLE_IO_VIDEO_DATA:
        result->reply=!v->pending || (uint64_t)at+q->bytes>=v->pending_description.bytes;
        error=compat_console_frontend_video_stage_data(v,serial,at,q->data,q->bytes);
        if(!result->reply)result->terminal_error=error;
        if(error || !v->pending_validated)return error;
        if(v->pending_description.kind==COMPAT_CONSOLE_VIDEO_SNAPSHOT)error=ntcon_exe_handoff(s,&q->state);
        else if(!(error=ntcon_exe_grid_stage(s,&v->pending_description,v->pending)))error=compat_console_frontend_video_commit_pending(v);
        if(error){compat_console_frontend_video_abort_pending(v);return error;}
        break;
    case COMPAT_CONSOLE_IO_VIDEO_TEXT:
        error=ntcon_exe_grid_materialize(s);
        if(error)return error;
        error=compat_console_frontend_video_text(v,serial);
        if(error)return error;
        break;
    case COMPAT_CONSOLE_IO_PREPEND_KEYS:case COMPAT_CONSOLE_IO_READ_INPUT:return ntcon_exe_input_op(s,q,r);
    case COMPAT_CONSOLE_IO_GET_TITLE_A:case COMPAT_CONSOLE_IO_SET_TITLE_A:case COMPAT_CONSOLE_IO_PUBLISH_TITLE_A:case COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A:
    case COMPAT_CONSOLE_IO_WINDOW_MODAL:return ntcon_exe_metadata_op(s,q,r);
    default:return ntcon_exe_grid_op(s,q,r);
    }
    /* A committed frame cannot be replayed if projection fails. */
    result->terminal_error=ntcon_exe_publish(s);
    return result->terminal_error;
}
static DWORD ntcon_exe_dispatch(void *context,const frontend_base_cancel *cancel,const compat_console_io_request *q,
                            compat_console_io_reply *r,frontend_base_result *result){
    ntcon_exe_frontend_session *s=context;
    DWORD op=q->operation;
    BOOL drain=op==COMPAT_CONSOLE_IO_BARRIER || op==COMPAT_CONSOLE_IO_PRESENT_BARRIER;
    if(!ntcon_exe_wire_shape(q))return ERROR_INVALID_DATA;
    if(s->snapshot && op!=COMPAT_CONSOLE_IO_SNAPSHOT_END && op!=COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION &&
       op!=COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A && op!=COMPAT_CONSOLE_IO_READ_CELLS_W)return ERROR_INVALID_DATA;
    if(s->video.pending && !drain && op!=COMPAT_CONSOLE_IO_VIDEO_DATA && op!=COMPAT_CONSOLE_IO_PUBLICATION_ABORT)return ERROR_INVALID_DATA;
    /* The reader owns the lock from SNAPSHOT_BEGIN through END or disconnect. */
    if(!s->snapshot)EnterCriticalSection(&s->lock);
    BOOL aborted=s->returned || s->fault;
    if(!aborted){
        if(!drain)r->error=ntcon_exe_apply(s,q,r,result);
        else if(s->video.pending)r->error=ERROR_BUSY;
        else if(op==COMPAT_CONSOLE_IO_PRESENT_BARRIER && s->video.published_serial!=q->state.mode)r->error=ERROR_NOT_FOUND;
        else if(op==COMPAT_CONSOLE_IO_BARRIER)r->error=ntcon_exe_grid_op(s,q,r);
    }
    if(!s->snapshot)LeaveCriticalSection(&s->lock);
    if(aborted)return ERROR_OPERATION_ABORTED;
    if(drain && !r->error)r->error=ntcon_exe_request(s,NTCON_EXE_STATE_DRAIN,cancel);
    r->result=!r->error;
    return 0;
}
static DWORD ntcon_exe_open(void *context){return ntcon_exe_request(context,NTCON_EXE_STATE_ATTACH,NULL);}
static void ntcon_exe_finish(void *context){
    ntcon_exe_frontend_session *s=context;
    if(!s->snapshot)EnterCriticalSection(&s->lock);
    s->snapshot=s->bound=FALSE;
    DWORD error=ntcon_exe_grid_materialize(s);
    if(error){
        s->grid.deferred=FALSE;
        InterlockedExchange(&s->fault,error);
        SetEvent(s->stop);
    }
    compat_console_frontend_video_reset(&s->video);
    if(s->holds){s->holds=0;s->changes|=NTCON_EXE_STATE_MODAL;}
    ntcon_exe_input_finish(s);
    SetEvent(s->wake);
    LeaveCriticalSection(&s->lock);
}
const frontend_base_ops ntcon_exe_frontend_console_ops={ntcon_exe_frontend_retire_console,ntcon_exe_frontend_prepare_requests,
    ntcon_exe_open,ntcon_exe_dispatch,ntcon_exe_finish};
