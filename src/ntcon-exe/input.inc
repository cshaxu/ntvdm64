/* A queue entry with EventType zero ends a physical source. Only keys
 * actually consumed by a channel create a release obligation for it. */
typedef struct { KEY_EVENT_RECORD key; uint64_t tag; BOOL returned; } transition;
struct key_log {
    key_log *next;
    const void *owner;
    uint64_t source;
    frontend_window_keyboard_state keys,base;
    transition *events;
    DWORD used,capacity;
    BOOL retired,defer;
};
static DWORD grow(void **p,DWORD *cap,DWORD needed,size_t stride)
{
    if(needed<=*cap)return 0;
    DWORD next=max(needed,*cap>MAXDWORD/2 ? needed : max(32u,*cap*2));
    void *mem=realloc(*p,next*stride);
    if(!mem)return ERROR_NOT_ENOUGH_MEMORY;
    *cap=next;
    *p=mem;
    return 0;
}
static DWORD reserve(frontend_session *s,DWORD n,BOOL front)
{
    if(n>MAXDWORD-s->count)return ERROR_ARITHMETIC_OVERFLOW;
    DWORD error=grow((void **)&s->queue,&s->capacity,s->count+n,sizeof(sample));
    if(error)return error;
    if(!SetEvent(s->input_ready))return GetLastError();
    if(front ? s->head<n : s->head>s->capacity-s->count-n){
        DWORD start=(s->capacity-s->count-n)/2+(front ? n : 0);
        memmove(s->queue+start,s->queue+s->head,s->count*sizeof(sample));
        s->head=start;
    }
    if(front)s->head-=n;
    s->count+=n;
    return 0;
}
static DWORD retire(frontend_session *);
static DWORD accept_input(void *context,const INPUT_RECORD *records,DWORD n)
{
    frontend_session *s=context;
    if(!records)return retire(s);
    if(!n)return 0;
    if(n>UINT64_MAX-s->receipt)return ERROR_ARITHMETIC_OVERFLOW;
    DWORD error=reserve(s,n,FALSE);
    if(error)return error;
    for(DWORD i=0;i<n;i++){
        unsigned id;
        const KEY_EVENT_RECORD *k=&records[i].Event.KeyEvent;
        BOOL tagged=records[i].EventType==KEY_EVENT && (k->wVirtualScanCode || k->wVirtualKeyCode!=VK_PACKET)
            && frontend_keyboard_key_identity(k,&id);
        s->queue[s->head+s->count-n+i]=(sample){records[i],s->source,tagged ? ++s->receipt : 0};
    }
    return 0;
}
static DWORD retire(frontend_session *s)
{
    INPUT_RECORD end={0};
    if(s->source==UINT64_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    DWORD error=accept_input(s,&end,1);
    if(error)return error;
    for(key_log *l=s->logs;l;l=l->next)if(l->source==s->source){
        l->retired=TRUE;
        l->defer=l->owner==s->owner;
    }
    ++s->source;
    return 0;
}
static lib_bool receive_event(void *context,const frontend_window_input *in)
{
    frontend_session *s=context;
    if(frontend_window_mouse_dispatch(&s->window_mouse,in,accept_input,s))return FALSE;
    return !frontend_keyboard_dispatch(&s->keyboard,in,accept_input,s);
}
static void prune(key_log **link,const void *owner,uint64_t current)
{
    while(*link){
        key_log *l=*link;
        if((owner && owner!=l->owner) || (current && (current==l->source || l->used || l->keys.held_count))){
            link=&l->next;
            continue;
        }
        *link=l->next;
        free(l->events);
        free(l);
    }
}
static key_log *pending_release(key_log *l,const void *owner)
{
    for(;l;l=l->next)
        if(l->owner==owner && l->retired && !l->defer && l->keys.held_count)return l;
    return NULL;
}
static DWORD signal_input(frontend_session *s)
{
    BOOL ready=s->count || pending_release(s->logs,s->owner);
    return (ready ? SetEvent(s->input_ready) : ResetEvent(s->input_ready)) ? 0 : GetLastError();
}
DWORD frontend_session_read_owned(frontend_session *s,BOOL peek,BOOL returnable,
    INPUT_RECORD *out,uint64_t *tags,DWORD limit,DWORD *count)
{
    key_log *logs=s->logs;
    DWORD pos=0,n=0,error=0;
    uint64_t serial=s->receipt;
    if(peek){
        if(!pending_release(logs,s->owner)){
            while(n<min(limit,s->count)){
                sample item=s->queue[s->head+n];
                if(!item.record.EventType)break;
                out[n]=item.record;
                if(tags)tags[n]=item.tag;
                ++n;
            }
            if(n==limit || n==s->count){*count=n;return 0;}
            n=0;
        }
        /* Replay only keyboard state on a boundary peek. Never copy history. */
        key_log **tail=&logs;
        logs=NULL;
        for(key_log *l=s->logs;l;l=l->next)if(l->owner==s->owner){
            *tail=calloc(1,sizeof(key_log));
            if(!*tail){error=ERROR_NOT_ENOUGH_MEMORY;break;}
            **tail=*l;
            (*tail)->events=NULL;
            (*tail)->next=NULL;
            tail=&(*tail)->next;
        }
    }
    while(!error && n<limit){
        key_log *l=pending_release(logs,s->owner);
        BOOL release=l!=NULL;
        sample item={0};
        if(!release){
            if(pos==s->count)break;
            item=s->queue[s->head+pos];
            if(item.tag || !item.record.EventType){
                for(l=logs;l;l=l->next)if(l->owner==s->owner && l->source==item.source)break;
                if(!item.record.EventType){
                    if(l){l->retired=TRUE;l->defer=FALSE;}
                    ++pos;
                    continue;
                }
                if(!l){
                    l=calloc(1,sizeof(*l));
                    if(!l){error=ERROR_NOT_ENOUGH_MEMORY;break;}
                    l->owner=s->owner;
                    l->source=item.source;
                    l->next=logs;
                    logs=l;
                }
            }
        }
        if(l){
            BOOL track=returnable || l->used;
            if(track && !peek){
                error=grow((void **)&l->events,&l->capacity,l->used+1,sizeof(transition));
                if(error)break;
                if(!l->used)l->base=l->keys;
            }
            if(release){
                if(track && serial==UINT64_MAX){error=ERROR_ARITHMETIC_OVERFLOW;break;}
                if(!frontend_window_keyboard_release_next(&l->keys,&item.record)){error=GetLastError();break;}
                if(track)item.tag=++serial;
            }else if(!frontend_keyboard_accept_record(&l->keys,&item.record.Event.KeyEvent)){
                error=ERROR_INVALID_DATA;
                break;
            }
            if(!peek && track)
                l->events[l->used++]=(transition){item.record.Event.KeyEvent,returnable || release ? item.tag : 0};
        }
        if(!release)++pos;
        out[n]=item.record;
        if(tags)tags[n]=item.tag;
        ++n;
    }
    *count=n;
    if(peek)prune(&logs,NULL,0);
    else{
        s->logs=logs;
        s->receipt=serial;
        s->head+=pos;
        s->count-=pos;
        prune(&s->logs,s->owner,s->source);
        if(n)error=0;
        if(!s->count)retain_first_error(&error,signal_input(s));
    }
    return error;
}

/* Each live receipt can be returned independently. The last
 * irrevocable write per key supersedes all older irrevocable writes,
 * including their lock states, regardless of any intervening returns. */
DWORD frontend_session_input_live(frontend_session *s,const uint64_t *live,DWORD n)
{
    if(!s || n>CONSOLE_IO_INPUT_LIVE_CAPACITY || (n && !live))return ERROR_INVALID_PARAMETER;
    for(key_log *l=s->logs;l;l=l->next)if(l->owner==s->owner && l->used){
        BYTE seen[768]={0};
        DWORD start=l->used;
        for(DWORD i=l->used;i;){
            transition t=l->events[--i];
            unsigned id=0;
            frontend_keyboard_key_identity(&t.key,&id);
            DWORD j=0;
            if(t.tag)while(j<n && t.tag!=live[j])++j;
            if(!t.tag || j==n){
                if(seen[id])continue;
                seen[id]=TRUE;
                t.tag=0;
            }
            l->events[--start]=t;
        }
        while(start<l->used && !l->events[start].tag)
            frontend_keyboard_accept_record(&l->base,&l->events[start++].key);
        l->used-=start;
        memmove(l->events,l->events+start,l->used*sizeof(transition));
    }
    prune(&s->logs,s->owner,s->source);
    return 0;
}
DWORD frontend_session_prepend_tagged(frontend_session *s,const INPUT_RECORD *r,const uint64_t *ids,DWORD n)
{
    if(!n)return 0;
    if(n>MAXDWORD-s->count)return ERROR_ARITHMETIC_OVERFLOW;
    if(n>CONSOLE_IO_INPUT_CAPACITY)return ERROR_INVALID_PARAMETER;
    struct { key_log *log; transition *event; BOOL last,boundary; } m[CONSOLE_IO_INPUT_CAPACITY];
    DWORD extra=0;
    /* Validate before reserving. Only the last return per source may need
     * a boundary. Any unread sample from that source still precedes its end. */
    for(DWORD i=n;i;){
        --i;
        key_log *l=s->logs;
        m[i].log=NULL;
        if(!ids || !ids[i])continue;
        DWORD k=0;
        for(;l;l=l->next)if(l->owner==s->owner){
            k=0;
            while(k<l->used && l->events[k].tag!=ids[i])++k;
            if(k<l->used)break;
        }
        if(!l)return ERROR_NOT_FOUND;
        transition *t=l->events+k;
        if(r[i].EventType!=KEY_EVENT || t->key.bKeyDown!=r[i].Event.KeyEvent.bKeyDown ||
            t->key.wVirtualKeyCode!=r[i].Event.KeyEvent.wVirtualKeyCode)return ERROR_INVALID_DATA;
        m[i].log=l;
        m[i].event=t;
        m[i].last=TRUE;
        for(DWORD j=i+1;j<n;j++){
            if(ids[i]==ids[j])return ERROR_INVALID_DATA;
            if(m[j].log==l)m[i].last=FALSE;
        }
        m[i].boundary=FALSE;
        if(m[i].last && l->retired){
            DWORD j=0;
            while(j<s->count && s->queue[s->head+j].source!=l->source)++j;
            m[i].boundary=j==s->count;
            extra+=m[i].boundary;
        }
    }
    DWORD error=reserve(s,n+extra,TRUE);
    if(error)return error;
    sample *next=s->queue+s->head;
    for(DWORD i=0;i<n;i++){
        key_log *l=m[i].log;
        *next++=(sample){r[i],l ? l->source : 0,l ? ids[i] : 0};
        if(!l)continue;
        m[i].event->returned=TRUE;
        if(!m[i].last)continue;
        if(m[i].boundary)*next++=(sample){.source=l->source};
        l->keys=l->base;
        DWORD keep=0;
        for(DWORD j=0;j<l->used;j++)if(!l->events[j].returned){
            frontend_keyboard_accept_record(&l->keys,&l->events[j].key);
            l->events[keep++]=l->events[j];
        }
        l->used=keep;
        if(l->retired)l->defer=TRUE;
    }
    return 0;
}
