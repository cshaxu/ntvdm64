/* Serialized by the session. The queue spans readers, the consumed key
 * history belongs only to the current pipe. A zero kind ends a source. */
#include <stdlib.h>

struct input_log {
    input_log *next;
    uint64_t source;
    console_io_input *events;
    DWORD count,capacity,checkpoint;
};

static DWORD input_grow(void **p,DWORD *capacity,DWORD needed,size_t size)
{
    if(needed<=*capacity)return 0;
    DWORD n=max(needed,*capacity>MAXDWORD/2 ? needed : max(32u,*capacity*2));
    void *next=realloc(*p,n*size);
    if(!next)return ERROR_NOT_ENOUGH_MEMORY;
    *p=next;*capacity=n;
    return 0;
}

static DWORD input_space(frontend_session *s,DWORD n,BOOL prepend,input_item **out)
{
    frontend_input *a=&s->input;
    if(n>MAXDWORD-a->count)return ERROR_ARITHMETIC_OVERFLOW;
    DWORD error=input_grow((void **)&a->fifo,&a->capacity,a->count+n,sizeof *a->fifo);
    if(error)return error;
    if(!SetEvent(s->input_ready))return GetLastError();
    if(prepend ? a->start<n : a->start>a->capacity-a->count-n){
        DWORD i=(a->capacity-a->count-n)/2+(prepend?n:0);
        if(a->count)memmove(a->fifo+i,a->fifo+a->start,a->count*sizeof *a->fifo);
        a->start=i;
    }
    if(prepend)a->start-=n;
    *out=a->fifo+a->start+(prepend?0:a->count);
    a->count+=n;
    return 0;
}

static uint64_t input_tag(const console_io_input *w)
{
    return ((uint64_t)w->receipt_high<<32)|w->receipt_low;
}
static void input_mark(console_io_input *w,uint64_t id)
{
    w->receipt_low=(DWORD)id;w->receipt_high=(DWORD)(id>>32);
}
static unsigned key_slot(const console_io_input *w)
{
    WORD scan=w->event.key.scan,vk=w->event.key.virtual_key;
    if(!scan)return vk && vk<=255 && vk!=VK_PACKET ? 512+vk : 0;
    if(!LOBYTE(scan) || (HIBYTE(scan) && HIBYTE(scan)!=0xe0))return 0;
    return LOBYTE(scan)+(HIBYTE(scan) || (w->event.key.control&ENHANCED_KEY) ? 256 : 0);
}
static DWORD input_keys(frontend_session *s,KEY_EVENT_RECORD *keys,DWORD count,BOOL physical)
{
    frontend_input *a=&s->input;
    if(count>UINT64_MAX-a->serial)return ERROR_ARITHMETIC_OVERFLOW;
    input_item *p;
    DWORD error=input_space(s,count,FALSE,&p);
    if(error)return error;
    for(DWORD i=0;i<count;++i){
        p[i]=(input_item){console_encode_key(keys+i),a->source};
        if(physical && key_slot(&p[i].wire))input_mark(&p[i].wire,++a->serial);
    }
    return 0;
}

static const struct {WORD scan,vk,flag;} modifier[]={
    {0x1d,VK_LCONTROL,LEFT_CTRL_PRESSED},{0x11d,VK_RCONTROL,RIGHT_CTRL_PRESSED},
    {0x38,VK_LMENU,LEFT_ALT_PRESSED},{0x138,VK_RMENU,RIGHT_ALT_PRESSED},
    {0x2a,VK_LSHIFT,SHIFT_PRESSED},{0x36,VK_RSHIFT,SHIFT_PRESSED}
};

/* Reconstruct the held set only at a source boundary. A returned receipt
 * removes precisely one transition, even for identical repeats. */
static BOOL input_release(const input_log *log,console_io_input *w)
{
    const console_io_input *down[768]={0};
    for(DWORD i=0;i<log->count;++i){
        const console_io_input *p=log->events+i;
        down[key_slot(p)]=p->event.key.key_down?p:NULL;
    }
    unsigned i=1;
    while(i<ARRAYSIZE(down) && !down[i])++i;
    if(i==ARRAYSIZE(down))return FALSE;
    *w=*down[i];down[i]=NULL;
    w->event.key.key_down=0;w->event.key.repeat=1;
    DWORD state=log->events[log->count-1].event.key.control&(CAPSLOCK_ON|NUMLOCK_ON|SCROLLLOCK_ON);
    if((i>=256 && i<512) || (w->event.key.control&ENHANCED_KEY))state|=ENHANCED_KEY;
    for(unsigned j=0;j<ARRAYSIZE(modifier);++j)
        if(down[modifier[j].scan] || down[512+modifier[j].vk])state|=modifier[j].flag;
    if(down[512+VK_SHIFT])state|=SHIFT_PRESSED;
    if(down[512+VK_CONTROL])state|=down[512+VK_CONTROL]->event.key.control&(LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED);
    if(down[512+VK_MENU])state|=down[512+VK_MENU]->event.key.control&(LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED);
    w->event.key.control=state;
    return TRUE;
}

/* Per key only the newest non-returnable transition can still matter.
 * Retain live transitions in order, regardless of the order of live IDs. */
static void input_compact(frontend_input *a,const BYTE *live,DWORD bytes,BOOL update)
{
    input_log **link=&a->log;
    while(*link){
        input_log *l=*link;
        BYTE seen[768]={0};
        DWORD start=l->count;
        for(DWORD i=l->count;i;){
            console_io_input w=l->events[--i];
            unsigned key=key_slot(&w);
            uint64_t id=input_tag(&w);
            DWORD j=0;
            if(id)while(j<bytes && memcmp(live+j,&id,sizeof id))j+=sizeof id;
            if(!id || (update && j==bytes)){
                if(seen[key])continue;
                seen[key]=1;
                input_mark(&w,0);
            }
            l->events[--start]=w;
        }
        l->count-=start;
        if(start)memmove(l->events,l->events+start,l->count*sizeof *l->events);
        BOOL active=l->source==a->source;
        for(DWORD i=0;!active && i<l->count;++i)
            active=input_tag(l->events+i)!=0 || l->events[i].event.key.key_down;
        if(active)link=&l->next;
        else {*link=l->next;free(l->events);free(l);}
    }
}

static DWORD input_read(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    frontend_input *a=&s->input;
    BOOL peek=q->operation==CONSOLE_IO_PEEK_INPUT;
    DWORD consumed=0,n=0,error=0;
    uint64_t serial=a->serial;
    if(!peek && q->state.mode)input_compact(a,q->data,q->bytes,TRUE);
    if(peek){
        DWORD limit=min(q->state.count,a->count);
        for(;n<limit;++n){
            const console_io_input *w=&a->fifo[a->start+n].wire;
            if(!w->type)break;
            memcpy(r->data+n*sizeof *w,w,sizeof *w);
        }
        if(n==limit){r->state.count=n;r->bytes=n*sizeof(console_io_input);return 0;}
        n=0;
    }
    if(peek)for(input_log *l=a->log;l;l=l->next)l->checkpoint=l->count;
    while(consumed<a->count && n<q->state.count){
        input_item item=a->fifo[a->start+consumed];
        console_io_input w=item.wire;
        BOOL boundary=!w.type;
        if(boundary || input_tag(&w)){
            input_log *l=a->log;
            while(l && l->source!=item.source)l=l->next;
            if(boundary){
                if(!l || !input_release(l,&w)){++consumed;continue;}
                if(serial==UINT64_MAX){error=ERROR_ARITHMETIC_OVERFLOW;break;}
                input_mark(&w,++serial);
            }
            if(!l){
                l=calloc(1,sizeof *l);
                if(!l){error=ERROR_NOT_ENOUGH_MEMORY;break;}
                l->source=item.source;l->next=a->log;a->log=l;
            }
            error=input_grow((void **)&l->events,&l->capacity,l->count+1,sizeof w);
            if(error)break;
            l->events[l->count]=w;
            if(!q->state.mode)input_mark(l->events+l->count,0);
            ++l->count;
        }
        memcpy(r->data+n*sizeof w,&w,sizeof w);
        if(!boundary)++consumed;
        ++n;
    }
    if(peek){
        for(input_log *l=a->log;l;l=l->next)l->count=l->checkpoint;
        input_compact(a,NULL,0,FALSE);
    }else{
        a->start+=consumed;a->count-=consumed;a->serial=serial;
        if(!q->state.mode)input_compact(a,NULL,0,FALSE);
        if(!a->count && !ResetEvent(s->input_ready))return GetLastError();
    }
    r->state.count=n;r->bytes=n*sizeof(console_io_input);
    return n?0:error;
}

static DWORD input_op(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    if(q->operation!=CONSOLE_IO_PREPEND_KEYS)return input_read(s,q,r);
    frontend_input *a=&s->input;
    DWORD count=q->state.count,n=0;
    input_item batch[2*CONSOLE_IO_INPUT_CAPACITY];
    console_io_input *drop[CONSOLE_IO_INPUT_CAPACITY]={0};
    for(DWORD i=0;i<count;++i){
        console_io_input w;
        memcpy(&w,q->data+i*sizeof w,sizeof w);
        if(w.type!=KEY_EVENT || w.reserved || w.event.key.key_down>1)return ERROR_INVALID_DATA;
        uint64_t id=input_tag(&w);
        if(!id){batch[n++]=(input_item){w,a->source};continue;}
        input_log *l=a->log;
        for(;l;l=l->next){
            for(DWORD j=0;j<l->count;++j)if(input_tag(l->events+j)==id){drop[i]=l->events+j;break;}
            if(drop[i])break;
        }
        if(!l)return ERROR_NOT_FOUND;
        for(DWORD j=0;j<i;++j)if(drop[j]==drop[i])return ERROR_INVALID_DATA;
        if(drop[i]->event.key.key_down!=w.event.key.key_down ||
            drop[i]->event.key.virtual_key!=w.event.key.virtual_key || !key_slot(&w))return ERROR_INVALID_DATA;
        batch[n++]=(input_item){w,l->source};
    }
    /* Returning an old source after its marker was drained needs a fresh
     * marker immediately after that source's final returned record. */
    for(DWORD i=count;i;){
        --i;
        uint64_t source=batch[i].source;
        if(source==a->source)continue;
        DWORD j=i+1;
        while(j<n && batch[j].source!=source)++j;
        if(j<n)continue;
        j=0;
        while(j<a->count && a->fifo[a->start+j].source!=source)++j;
        if(j<a->count)continue;
        memmove(batch+i+2,batch+i+1,(n-i-1)*sizeof *batch);
        batch[i+1]=(input_item){.source=source};++n;
    }
    input_item *dest;
    DWORD error=input_space(s,n,TRUE,&dest);
    if(error)return error;
    memcpy(dest,batch,n*sizeof *batch);
    for(DWORD i=0;i<count;++i)if(drop[i])drop[i]->type=0;
    for(input_log *l=a->log;l;l=l->next){
        DWORD kept=0;
        for(DWORD i=0;i<l->count;++i)if(l->events[i].type)l->events[kept++]=l->events[i];
        l->count=kept;
    }
    r->state.count=count;
    return 0;
}

static DWORD input_geometry(frontend_session *s,WORD width,WORD height,BOOL window)
{
    frontend_input *a=&s->input;
    a->width=width;a->height=height;
    window=window && width && height && a->attached;
    if(a->inside==window)return 0;
    input_item *p;
    DWORD error=input_space(s,1,FALSE,&p);
    if(error)return error;
    *p=(input_item){.wire.type=CONSOLE_INPUT_FRAME_MOUSE,.source=a->source};
    p->wire.event.frame=window?(console_frame_mouse_input){.width=width,.height=height,.action=CONSOLE_MOUSE_ENTER}:
        (console_frame_mouse_input){.action=CONSOLE_MOUSE_LEAVE};
    a->inside=window;
    return 0;
}

static DWORD input_mouse(frontend_session *s,const kvm_input_event *e,BOOL window,DWORD state)
{
    frontend_input *a=&s->input;
    DWORD before=a->buttons&~a->blocked;
    DWORD raw=e->data.mouse.buttons;
    if(!a->attached){a->blocked=a->buttons=raw;return 0;}
    DWORD buttons=raw&~a->blocked;
    COORD point=a->point;
    console_io_input w={0};
    if(window){
        if(!a->inside)return 0;
        for(unsigned i=0;i<ARRAYSIZE(modifier);++i)
            if(a->physical[modifier[i].scan]==2)state&=~modifier[i].flag;
        w.type=CONSOLE_INPUT_FRAME_MOUSE;
        w.event.frame=(console_frame_mouse_input){e->data.mouse.delta_x,e->data.mouse.delta_y,
            a->width,a->height,(WORD)(state&511),(BYTE)buttons,
            e->data.mouse.double_click && buttons?CONSOLE_MOUSE_DOUBLE:CONSOLE_MOUSE_MOVE};
        LONG x=e->data.mouse.wheel_x,y=e->data.mouse.wheel_y;
        if(x || y){
            input_item *items;
            BOOL move=w.event.frame.dx || w.event.frame.dy || before!=buttons || e->data.mouse.double_click;
            DWORD error=input_space(s,move+!!x+!!y,FALSE,&items);
            if(error)return error;
            a->buttons=raw;a->blocked&=raw;
            if(move)*items++=(input_item){w,a->source};
            w.event.frame.action=CONSOLE_MOUSE_WHEEL;
            w.event.frame.dx=x;w.event.frame.dy=0;
            if(x)*items++=(input_item){w,a->source};
            w.event.frame.dx=0;w.event.frame.dy=y;
            if(y)*items=(input_item){w,a->source};
            return 0;
        }
    }else{
        if(e->data.mouse.cell_valid){
            SMALL_RECT page=s->grid.view;
            LONG x=e->data.mouse.absolute_x,y=e->data.mouse.absolute_y;
            if(x<0 || y<0 || x>page.Right-page.Left || y>page.Bottom-page.Top)return 0;
            point=(COORD){(SHORT)(x+page.Left),(SHORT)(y+page.Top)};
        }else if(!before || !a->point_valid)return 0;
        LONG wheel=e->data.mouse.wheel_x?e->data.mouse.wheel_x:e->data.mouse.wheel_y;
        w.type=MOUSE_EVENT;
        w.event.mouse.x=point.X;w.event.mouse.y=point.Y;
        w.event.mouse.buttons=buttons|((DWORD)wheel<<16);
        w.event.mouse.control=a->controls;
        w.event.mouse.flags=wheel?(e->data.mouse.wheel_x?MOUSE_HWHEELED:MOUSE_WHEELED):
            e->data.mouse.double_click?DOUBLE_CLICK:before==buttons?MOUSE_MOVED:0;
    }
    input_item *p;
    DWORD error=input_space(s,1,FALSE,&p);
    if(error)return error;
    *p=(input_item){w,a->source};
    if(!window){a->point=point;a->point_valid=TRUE;}
    a->buttons=raw;a->blocked&=raw;
    return 0;
}

static DWORD input_flush_layout(frontend_input *a)
{
    BYTE state[256]={0};
    WCHAR discard[16];
    if(a->layout && ToUnicodeEx(VK_SPACE,0x39,state,discard,ARRAYSIZE(discard),0,a->layout)<0)
        return ERROR_INVALID_STATE;
    a->layout=NULL;
    return 0;
}

static DWORD input_reset(frontend_session *s)
{
    frontend_input *a=&s->input;
    DWORD error=input_flush_layout(a);
    if(!error && a->buttons)error=input_mouse(s,&(kvm_input_event){0},a->inside,0);
    if(error)return error;
    if(a->count || a->log){
        input_item *p;
        if((error=input_space(s,1,FALSE,&p)))return error;
        *p=(input_item){.source=a->source};
    }
    ++a->source;
    memset(a->physical,0,sizeof a->physical);
    a->controls=a->buttons=a->blocked=a->point_valid=0;
    return 0;
}

static DWORD input_window_key(frontend_session *s,const lib_key_event *k,HKL layout,DWORD controls)
{
    frontend_input *a=&s->input;
    if(!layout || k->scan_code>255)return ERROR_INVALID_DATA;
    if(a->layout!=layout){
        DWORD error=input_flush_layout(a);
        if(error)return error;
        a->layout=layout;
    }
    KEY_EVENT_RECORD keys[16]={0},key={TRUE,1,VK_PACKET};
    WCHAR chars[16]={0};
    int n=1;
    if(!k->scan_code){
        DWORD c=k->scalar;
        if(!c || c>0x10ffff || (c>=0xd800 && c<=0xdfff))return ERROR_NO_UNICODE_TRANSLATION;
        if(c<=65535)chars[0]=(WCHAR)c;
        else {chars[0]=(WCHAR)(0xd800+((c-65536)>>10));chars[1]=(WCHAR)(0xdc00+(c&1023));n=2;}
    }else{
        BOOL extended=(k->flags&LIB_KEY_FLAG_EXTENDED)!=0;
        WORD scan=k->scan_code|(extended?0xe000:0);
        WORD vk=(WORD)MapVirtualKeyExW(scan,MAPVK_VSC_TO_VK_EX,layout);
        switch(k->key){
        case LIB_KEY_CONTROL:vk=VK_CONTROL;break;
        case LIB_KEY_ALT:vk=VK_MENU;break;
        case LIB_KEY_SHIFT:vk=VK_SHIFT;break;
        case LIB_KEY_BREAK:vk=VK_CANCEL;break;
        case LIB_KEY_PAUSE:vk=VK_PAUSE;break;
        case LIB_KEY_PRINT_SCREEN:vk=VK_SNAPSHOT;break;
        }
        if(!vk || vk>255)return ERROR_INVALID_DATA;
        DWORD state=controls&(CAPSLOCK_ON|NUMLOCK_ON|SCROLLLOCK_ON);
        if(extended)state|=ENHANCED_KEY;
        if(k->modifiers&LIB_KEY_MODIFIER_SHIFT)state|=SHIFT_PRESSED;
        BYTE pressed[256]={0};
        for(unsigned i=0;i<4;i+=2)if(k->modifiers&(i?LIB_KEY_MODIFIER_ALT:LIB_KEY_MODIFIER_CONTROL)){
            DWORD mask=modifier[i].flag|modifier[i+1].flag,held=0;
            for(unsigned j=i;j<i+2;++j)if(a->physical[modifier[j].scan]==1)held|=modifier[j].flag;
            state|=held?held:controls&mask?controls&mask:modifier[i].flag;
            pressed[i?VK_MENU:VK_CONTROL]=128;
            for(unsigned j=i;j<i+2;++j)if(state&modifier[j].flag)pressed[modifier[j].vk]=128;
        }
        key=(KEY_EVENT_RECORD){k->pressed,k->repeat_count?k->repeat_count:1,vk,k->scan_code,{0},state};
        if(k->pressed){
            pressed[VK_CAPITAL]=!!(state&CAPSLOCK_ON);
            if(state&SHIFT_PRESSED)pressed[VK_SHIFT]=128;
            pressed[vk]=128;
            n=ToUnicodeEx(vk,k->scan_code,pressed,chars,ARRAYSIZE(chars),0,layout);
            if(n<=0){n=1;chars[0]=0;}
        }
    }
    for(int i=0;i<n;++i){
        keys[i]=key;keys[i].uChar.UnicodeChar=chars[i];
        if(i+1<n){keys[i].wVirtualKeyCode=VK_PACKET;keys[i].wVirtualScanCode=0;}
    }
    return input_keys(s,keys,n,TRUE);
}

static DWORD input_event(frontend_session *s,const kvm_input_event *e,BOOL window,HKL layout,DWORD controls)
{
    frontend_input *a=&s->input;
    if(e->type==KVM_EVENT_INPUT_RESET || e->type==KVM_EVENT_SOURCE_RETIRED)return input_reset(s);
    if(e->type==KVM_EVENT_MOUSE)return input_mouse(s,e,window,controls);
    if(e->type!=KVM_EVENT_KEY)return 0;
    const lib_key_event *k=&e->data.key;
    if(window){
        if(k->scan_code && k->scan_code<256){
            BYTE *slot=a->physical+k->scan_code+((k->flags&LIB_KEY_FLAG_EXTENDED)?256:0);
            BOOL block=!a->attached || *slot==2;
            *slot=!k->pressed?0:block?2:1;
            if(block)return 0;
        }
        return a->attached?input_window_key(s,k,layout,controls):0;
    }
    a->controls=k->control_state&255;
    KEY_EVENT_RECORD key={k->pressed,k->repeat_count,k->virtual_key,k->source_scan_code,{k->utf16},k->control_state};
    return input_keys(s,&key,1,TRUE);
}

static DWORD input_control(frontend_session *s,BOOL brk)
{
    if(!s->input.attached)return 0;
    WORD vk=brk?VK_CANCEL:'C',scan=brk?0x46:0x2e;
    KEY_EVENT_RECORD chord[]={{TRUE,1,VK_CONTROL,0x1d,{0},LEFT_CTRL_PRESSED},
        {TRUE,1,vk,scan,{3},LEFT_CTRL_PRESSED},{FALSE,1,vk,scan,{0},LEFT_CTRL_PRESSED},
        {FALSE,1,VK_CONTROL,0x1d}};
    return input_keys(s,chord,4,FALSE);
}

static DWORD input_begin(frontend_session *s)
{
    s->input.attached=TRUE;
    DWORD error=input_geometry(s,(WORD)s->width,(WORD)s->height,s->window);
    if(error)s->input.attached=FALSE;
    return error;
}
static void input_finish(frontend_session *s)
{
    frontend_input *a=&s->input;
    while(a->log){
        input_log *l=a->log;
        a->log=l->next;free(l->events);free(l);
    }
    a->attached=a->inside=FALSE;
    for(unsigned i=0;i<ARRAYSIZE(a->physical);++i)if(a->physical[i])a->physical[i]=2;
    a->blocked=a->buttons;
    DWORD n=0;
    for(DWORD i=0;i<a->count;++i){
        input_item item=a->fifo[a->start+i];
        if(!item.wire.type || item.wire.type==KEY_EVENT)a->fifo[n++]=item;
    }
    a->start=0;a->count=n;
    if(!n && s->input_ready)ResetEvent(s->input_ready);
}
static void input_dispose(frontend_session *s)
{
    input_finish(s);
    free(s->input.fifo);
}
