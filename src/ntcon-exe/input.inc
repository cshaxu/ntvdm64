#include <stdlib.h>

static DWORD input_grow(void **buffer,DWORD *capacity,DWORD need,size_t stride)
{
    if(*capacity>=need)return 0;
    DWORD n=*capacity<=MAXDWORD/2?max(32u,*capacity*2):need;
    n=max(n,need);
    void *p=realloc(*buffer,stride*n);
    if(!p)return ERROR_NOT_ENOUGH_MEMORY;
    *buffer=p;*capacity=n;
    return 0;
}

/* The session lock keeps the reservation private until the producer returns. */
static DWORD input_space(frontend_session *s,DWORD n,BOOL front,input_item **out)
{
    frontend_input *a=&s->input;
    if(a->count>MAXDWORD-n)return ERROR_ARITHMETIC_OVERFLOW;
    DWORD total=a->count+n,err=input_grow((void **)&a->fifo,&a->capacity,total,sizeof(input_item));
    if(err)return err;
    if(!SetEvent(s->input_ready))return GetLastError();
    DWORD prefix=front?n:0;
    if(a->start<prefix || a->start-prefix>a->capacity-total){
        DWORD pos=(a->capacity-total)/2+prefix;
        memmove(a->fifo+pos,a->fifo+a->start,a->count*sizeof(input_item));
        a->start=pos;
    }
    a->start-=prefix;
    *out=&a->fifo[a->start+(front?0:a->count)];
    a->count=total;
    return 0;
}

static uint64_t input_tag(const console_io_input *w)
{
    uint64_t id;
    memcpy(&id,(const BYTE *)w+offsetof(console_io_input,receipt_low),sizeof id);
    return id;
}
static void input_mark(console_io_input *w,uint64_t id){memcpy((BYTE *)w+offsetof(console_io_input,receipt_low),&id,sizeof id);}

static unsigned input_slot(const console_io_input *w)
{
    WORD code=w->event.key.scan,v=w->event.key.virtual_key;
    if(!code)return v && v<256 && v!=VK_PACKET?512+v:0;
    if(!LOBYTE(code) || (code>255 && HIBYTE(code)!=0xe0))return 0;
    return LOBYTE(code)+((code>255 || (w->event.key.control&ENHANCED_KEY))?256:0);
}

static DWORD input_keys(frontend_session *s,const KEY_EVENT_RECORD *keys,DWORD n,BOOL track)
{
    frontend_input *a=&s->input;
    if(UINT64_MAX-a->serial<n)return ERROR_ARITHMETIC_OVERFLOW;
    input_item *dst;
    DWORD err=input_space(s,n,FALSE,&dst);
    if(err)return err;
    for(DWORD i=0;i<n;i++){
        dst[i]=(input_item){console_encode_key(&keys[i]),a->source};
        if(track && input_slot(&dst[i].wire))input_mark(&dst[i].wire,++a->serial);
    }
    return 0;
}

static const struct {unsigned slot,vk,mask;} sides[]={
    {29,VK_LCONTROL,LEFT_CTRL_PRESSED},{285,VK_RCONTROL,RIGHT_CTRL_PRESSED},
    {56,VK_LMENU,LEFT_ALT_PRESSED},{312,VK_RMENU,RIGHT_ALT_PRESSED},
    {42,VK_LSHIFT,SHIFT_PRESSED},{54,VK_RSHIFT,SHIFT_PRESSED}
};
enum { lock_bits=CAPSLOCK_ON|SCROLLLOCK_ON|NUMLOCK_ON };

/* A source marker stays queued until every delivered make has a break. */
static BOOL input_break(input_log *l,console_io_input *out)
{
    console_io_input *held[768]={0};
    for(DWORD i=0;i<l->used;i++){
        console_io_input *p=&l->keys[i];
        held[input_slot(p)]=p->event.key.key_down?p:NULL;
    }
    unsigned slot=1;
    while(slot<ARRAYSIZE(held) && !held[slot])slot++;
    if(slot==ARRAYSIZE(held))return FALSE;
    *out=*held[slot];held[slot]=NULL;
    DWORD flags=l->keys[l->used-1].event.key.control&lock_bits;
    flags|=slot>=256 && slot<512?ENHANCED_KEY:out->event.key.control&ENHANCED_KEY;
    for(unsigned i=0;i<ARRAYSIZE(sides);i++)
        if(held[sides[i].slot] || held[512+sides[i].vk])flags|=sides[i].mask;
    if(held[512+VK_SHIFT])flags|=SHIFT_PRESSED;
    if(held[512+VK_MENU])flags|=held[512+VK_MENU]->event.key.control&(LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED);
    if(held[512+VK_CONTROL])flags|=held[512+VK_CONTROL]->event.key.control&(LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED);
    out->event.key.key_down=0;out->event.key.repeat=1;out->event.key.control=flags;
    return TRUE;
}

static void input_free(input_log **link)
{
    input_log *l=*link;
    *link=l->next;
    free(l->keys);free(l);
}

/* Keep live IDs in delivery order plus the last settled transition per key. */
static void input_compact(frontend_input *a,const BYTE *live,DWORD bytes,BOOL update)
{
    for(input_log **link=&a->log;*link;){
        input_log *l=*link;
        console_io_input *settled[768]={0};
        for(DWORD i=0;i<l->used;i++){
            console_io_input *p=&l->keys[i];
            if(!p->type)continue;
            if(input_tag(p)){
                if(!update)continue;
                DWORD j=0;
                uint64_t id=input_tag(p);
                while(j<bytes && memcmp(&id,live+j,sizeof id))j+=sizeof id;
                if(j<bytes)continue;
                input_mark(p,0);
            }
            unsigned slot=input_slot(p);
            if(settled[slot])settled[slot]->type=0;
            settled[slot]=p;
        }
        DWORD n=0;
        BOOL keep=l->source==a->source;
        for(DWORD i=0;i<l->used;i++)if(l->keys[i].type){
            console_io_input w=l->keys[i];
            if(input_tag(&w) || w.event.key.key_down)keep=TRUE;
            l->keys[n++]=w;
        }
        l->used=n;
        if(keep)link=&l->next;
        else input_free(link);
    }
}

static DWORD input_prepend(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    frontend_input *a=&s->input;
    input_item items[2*CONSOLE_IO_INPUT_CAPACITY],*end=items+ARRAYSIZE(items),*first=end,*dst;
    console_io_input *undo[CONSOLE_IO_INPUT_CAPACITY];
    DWORD used=0;
    for(DWORD i=q->state.count;i;){
        console_io_input w;
        memcpy(&w,q->data+(--i)*sizeof w,sizeof w);
        if(w.type!=KEY_EVENT || w.reserved || w.event.key.key_down>1)return ERROR_INVALID_DATA;
        uint64_t id=input_tag(&w),source=a->source;
        if(id){
            console_io_input *p=NULL;
            for(input_log *l=a->log;l && !p;l=l->next)
                for(DWORD j=0;j<l->used;j++)if(input_tag(&l->keys[j])==id){source=l->source;p=&l->keys[j];break;}
            if(!p)return ERROR_NOT_FOUND;
            if(!input_slot(&w) || p->event.key.virtual_key!=w.event.key.virtual_key ||
                p->event.key.key_down!=w.event.key.key_down)return ERROR_INVALID_DATA;
            for(DWORD j=0;j<used;j++)if(undo[j]==p)return ERROR_INVALID_DATA;
            undo[used++]=p;
        }
        if(source!=a->source){
            input_item *tail=first;
            while(tail!=end && tail->source!=source)tail++;
            DWORD j=0;
            while(j<a->count && a->fifo[a->start+j].source!=source)j++;
            if(tail==end && j==a->count)*--first=(input_item){.source=source};
        }
        *--first=(input_item){w,source};
    }
    DWORD err=input_space(s,(DWORD)(end-first),TRUE,&dst);
    if(err)return err;
    memcpy(dst,first,(end-first)*sizeof *dst);
    while(used)undo[--used]->type=0;
    input_compact(a,NULL,0,FALSE);
    r->state.count=q->state.count;
    return 0;
}

static DWORD input_op(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    if(q->operation==CONSOLE_IO_PREPEND_KEYS)return input_prepend(s,q,r);
    frontend_input *a=&s->input;
    BOOL peek=q->operation==CONSOLE_IO_PEEK_INPUT;
    if(peek){
        DWORD n=min(a->count,q->state.count),i=0;
        for(;i<n && a->fifo[a->start+i].wire.type;i++)
            memcpy(r->data+i*sizeof(console_io_input),&a->fifo[a->start+i].wire,sizeof(console_io_input));
        if(i==n){r->state.count=n;r->bytes=n*sizeof(console_io_input);return 0;}
        /* Only a source boundary can synthesize keys during a peek. */
        for(input_log *l=a->log;l;l=l->next)l->saved=l->used;
    }
    else if(q->state.mode)input_compact(a,q->data,q->bytes,TRUE);
    DWORD taken=0,n=0,err=0;
    uint64_t serial=a->serial;
    while(taken<a->count && n<q->state.count){
        input_item *item=&a->fifo[a->start+taken];
        console_io_input w=item->wire;
        if(!w.type || input_tag(&w)){
            input_log **link=&a->log;
            while(*link && (*link)->source!=item->source)link=&(*link)->next;
            input_log *l=*link;
            if(!w.type){
                if(!l || !input_break(l,&w)){taken++;continue;}
                if(serial==UINT64_MAX){err=ERROR_ARITHMETIC_OVERFLOW;break;}
                input_mark(&w,serial+1);
            }else if(!l){
                *link=l=calloc(1,sizeof *l);
                if(!l){err=ERROR_NOT_ENOUGH_MEMORY;break;}
                l->source=item->source;
            }
            err=input_grow((void **)&l->keys,&l->allocated,l->used+1,sizeof w);
            if(err)break;
            l->keys[l->used++]=w;
            if(!q->state.mode)input_mark(&l->keys[l->used-1],0);
        }
        if(item->wire.type)taken++;
        else serial++;
        memcpy(r->data+n*sizeof w,&w,sizeof w);
        n++;
    }
    if(peek){for(input_log *l=a->log;l;l=l->next)l->used=l->saved;}
    else{
        a->serial=serial;a->start+=taken;a->count-=taken;
        if(!a->count && !ResetEvent(s->input_ready))return GetLastError();
    }
    if(peek || !q->state.mode)input_compact(a,NULL,0,FALSE);
    r->bytes=n*sizeof(console_io_input);r->state.count=n;
    return n?0:err;
}

static DWORD input_geometry(frontend_session *s,WORD width,WORD height,BOOL window)
{
    frontend_input *a=&s->input;
    a->width=width;a->height=height;
    BOOL enter=window && a->attached && width && height;
    if(enter==a->inside)return 0;
    input_item *dst;
    DWORD err=input_space(s,1,FALSE,&dst);
    if(!err){
        *dst=(input_item){.wire={.type=CONSOLE_INPUT_FRAME_MOUSE,.event.frame={
            .width=enter?width:0,.height=enter?height:0,.action=enter?CONSOLE_MOUSE_ENTER:CONSOLE_MOUSE_LEAVE}},
            .source=a->source};
        a->inside=enter;
    }
    return err;
}

static DWORD input_pointer(frontend_session *s,const kvm_input_event *e,BOOL window,DWORD flags)
{
    frontend_input *a=&s->input;
    DWORD raw=e->data.mouse.buttons,buttons=raw&~a->blocked,last=a->buttons&~a->blocked;
    if(!a->attached){a->buttons=a->blocked=raw;return 0;}
    LONG h=e->data.mouse.wheel_x,v=e->data.mouse.wheel_y;
    BOOL twice=e->data.mouse.double_click;
    input_item *dst;
    if(window){
        if(!a->inside)return 0;
        LONG x=e->data.mouse.delta_x,y=e->data.mouse.delta_y;
        BOOL move=x || y || twice || buttons!=last || (!h && !v);
        DWORD err=input_space(s,move+!!h+!!v,FALSE,&dst);
        if(err)return err;
        for(unsigned i=0;i<ARRAYSIZE(sides);i++)if(a->physical[sides[i].slot]==2)flags&=~sides[i].mask;
        console_frame_mouse_input frames[]={
            {x,y,a->width,a->height,(WORD)(flags&511),(BYTE)buttons,twice && buttons?CONSOLE_MOUSE_DOUBLE:CONSOLE_MOUSE_MOVE},
            {h,0,a->width,a->height,(WORD)(flags&511),(BYTE)buttons,CONSOLE_MOUSE_WHEEL},
            {0,v,a->width,a->height,(WORD)(flags&511),(BYTE)buttons,CONSOLE_MOUSE_WHEEL}};
        for(int i=!move;i<3;i++)if(!i || frames[i].dx || frames[i].dy)
            *dst++=(input_item){.wire={.type=CONSOLE_INPUT_FRAME_MOUSE,.event.frame=frames[i]},.source=a->source};
    }else{
        COORD cell=a->point;
        if(e->data.mouse.cell_valid){
            SMALL_RECT view=s->grid.view;
            LONG x=e->data.mouse.absolute_x,y=e->data.mouse.absolute_y;
            if(x<0 || y<0 || x>view.Right-view.Left || y>view.Bottom-view.Top)return 0;
            cell=(COORD){(SHORT)(view.Left+x),(SHORT)(view.Top+y)};
        }else if(!last || !a->point_valid)return 0;
        DWORD err=input_space(s,1,FALSE,&dst);
        if(err)return err;
        flags=h?MOUSE_HWHEELED:v?MOUSE_WHEELED:twice?DOUBLE_CLICK:buttons==last?MOUSE_MOVED:0;
        *dst=(input_item){.wire={.type=MOUSE_EVENT,.event.mouse={
            cell.X,cell.Y,buttons|((DWORD)(h?h:v)<<16),a->controls,flags}},.source=a->source};
        a->point=cell;a->point_valid=TRUE;
    }
    a->blocked&=raw;a->buttons=raw;
    return 0;
}

static DWORD input_flush_layout(frontend_input *a)
{
    WCHAR discard[16];
    if(a->layout && ToUnicodeEx(VK_SPACE,0x39,(BYTE[256]){0},discard,16,0,a->layout)<0)return ERROR_INVALID_STATE;
    a->layout=NULL;
    return 0;
}

static DWORD input_reset(frontend_session *s)
{
    frontend_input *a=&s->input;
    DWORD err=input_flush_layout(a);
    if(!err && a->buttons)err=input_pointer(s,&(kvm_input_event){0},a->inside,0);
    if(err)return err;
    if(a->log || a->count){
        input_item *dst;
        if((err=input_space(s,1,FALSE,&dst)))return err;
        *dst=(input_item){.source=a->source};
    }
    a->source++;
    a->point_valid=a->blocked=a->buttons=a->controls=0;
    ZeroMemory(a->physical,sizeof a->physical);
    return 0;
}

static DWORD input_event(frontend_session *s,const kvm_input_event *e,BOOL window,HKL layout,DWORD flags)
{
    frontend_input *a=&s->input;
    if(e->type==KVM_EVENT_MOUSE)return input_pointer(s,e,window,flags);
    if(e->type==KVM_EVENT_INPUT_RESET || e->type==KVM_EVENT_SOURCE_RETIRED)return input_reset(s);
    if(e->type!=KVM_EVENT_KEY)return 0;
    const lib_key_event *k=&e->data.key;
    if(!window){
        KEY_EVENT_RECORD key={k->pressed,k->repeat_count,k->virtual_key,k->source_scan_code,{k->utf16},k->control_state};
        a->controls=LOBYTE(k->control_state);
        return input_keys(s,&key,1,TRUE);
    }
    /* Text typeahead belongs to the session across a reader change.
       A replacement graphics owner must establish its own input first. */
    BOOL blocked=!a->attached && s->graphics;
    WORD scan=k->scan_code;
    BOOL ext=!!(k->flags&LIB_KEY_FLAG_EXTENDED);
    if(scan && scan<=255){
        BYTE *held=&a->physical[scan+ext*256];
        BOOL suppress=blocked || *held==2;
        *held=k->pressed?(suppress?2:1):0;
        if(suppress)return 0;
    }
    if(blocked)return 0;
    if(!layout || scan>255)return ERROR_INVALID_DATA;
    if(layout!=a->layout){
        DWORD err=input_flush_layout(a);
        if(err)return err;
        a->layout=layout;
    }
    KEY_EVENT_RECORD batch[16];
    WCHAR text[16]={0};
    int n=1;
    WORD vk=VK_PACKET,repeat=1;
    DWORD state=0;
    if(!scan){
        DWORD c=k->scalar;
        if(!c || c>0x10ffff || (c>=0xd800 && c<0xe000))return ERROR_NO_UNICODE_TRANSLATION;
        if(c>0xffff){text[0]=(WCHAR)(0xd7c0+(c>>10));text[1]=(WCHAR)(0xdc00+(c&1023));n=2;}
        else text[0]=(WCHAR)c;
    }else{
        static const struct {lib_key code;WORD value;} special[]={
            {LIB_KEY_ALT,VK_MENU},{LIB_KEY_SHIFT,VK_SHIFT},{LIB_KEY_CONTROL,VK_CONTROL},
            {LIB_KEY_BREAK,VK_CANCEL},{LIB_KEY_PRINT_SCREEN,VK_SNAPSHOT},{LIB_KEY_PAUSE,VK_PAUSE}};
        vk=(WORD)MapVirtualKeyExW(scan|(ext?0xe000:0),MAPVK_VSC_TO_VK_EX,layout);
        for(unsigned i=0;i<ARRAYSIZE(special);i++)if(k->key==special[i].code)vk=special[i].value;
        if(!vk || vk>255)return ERROR_INVALID_DATA;
        repeat=max(1,k->repeat_count);
        state=(flags&lock_bits)|(ext?ENHANCED_KEY:0);
        BYTE map[256]={0};
        if(k->modifiers&LIB_KEY_MODIFIER_SHIFT){state|=SHIFT_PRESSED;map[VK_SHIFT]=128;}
        for(unsigned i=0;i<4;i+=2){
            if(!(k->modifiers&(i?LIB_KEY_MODIFIER_ALT:LIB_KEY_MODIFIER_CONTROL)))continue;
            DWORD pair=sides[i].mask|sides[i+1].mask;
            for(unsigned j=i;j<=i+1;j++)if(a->physical[sides[j].slot]==1)state|=sides[j].mask;
            if(!(state&pair))state|=(flags&pair)?flags&pair:sides[i].mask;
            map[i?VK_MENU:VK_CONTROL]=128;
        }
        if(k->pressed){
            for(unsigned i=0;i<4;i++)if(state&sides[i].mask)map[sides[i].vk]=128;
            map[VK_CAPITAL]=!!(state&CAPSLOCK_ON);map[vk]=128;
            n=ToUnicodeEx(vk,scan,map,text,ARRAYSIZE(text),0,layout);
            if(n<1){text[0]=0;n=1;}
        }
    }
    for(int i=0;i<n;i++)batch[i]=(KEY_EVENT_RECORD){!scan || k->pressed,repeat,
        i==n-1?vk:VK_PACKET,i==n-1?scan:0,{text[i]},state};
    return input_keys(s,batch,n,TRUE);
}

static DWORD input_control(frontend_session *s,BOOL brk)
{
    if(!s->input.attached)return 0;
    KEY_EVENT_RECORD keys[4]={{TRUE,1,VK_CONTROL,29,{0},LEFT_CTRL_PRESSED},
        {TRUE,1,brk?VK_CANCEL:'C',brk?70:46,{3},LEFT_CTRL_PRESSED}};
    keys[2]=keys[1];keys[2].bKeyDown=FALSE;keys[2].uChar.UnicodeChar=0;
    keys[3]=(KEY_EVENT_RECORD){FALSE,1,VK_CONTROL,29};
    return input_keys(s,keys,4,FALSE);
}

static DWORD input_begin(frontend_session *s)
{
    s->input.attached=TRUE;
    DWORD err=input_geometry(s,(WORD)s->width,(WORD)s->height,s->window);
    s->input.attached=!err;
    return err;
}
static void input_finish(frontend_session *s)
{
    frontend_input *a=&s->input;
    while(a->log)input_free(&a->log);
    a->attached=a->inside=FALSE;a->blocked=a->buttons;
    for(unsigned i=0;i<ARRAYSIZE(a->physical);i++)if(a->physical[i])a->physical[i]=2;
    DWORD end=a->start+a->count;
    a->count=0;
    for(DWORD i=a->start;i<end;i++)
        if(a->fifo[i].wire.type<=KEY_EVENT)a->fifo[a->count++]=a->fifo[i];
    a->start=0;
    if(!a->count && s->input_ready)ResetEvent(s->input_ready);
}
static void input_dispose(frontend_session *s){input_finish(s);free(s->input.fifo);}
