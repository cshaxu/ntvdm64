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
static DWORD input_space(frontend_session *s,DWORD n,BOOL front,console_io_input **out)
{
    frontend_input *a=&s->input;
    if(a->count>MAXDWORD-n)return ERROR_ARITHMETIC_OVERFLOW;
    DWORD total=a->count+n,err=input_grow((void **)&a->fifo,&a->capacity,total,sizeof(console_io_input));
    if(err)return err;
    if(!SetEvent(s->input_ready))return GetLastError();
    DWORD prefix=front?n:0;
    if(a->start<prefix || a->start-prefix>a->capacity-total){
        DWORD pos=(a->capacity-total)/2+prefix;
        memmove(a->fifo+pos,a->fifo+a->start,a->count*sizeof(console_io_input));
        a->start=pos;
    }
    a->start-=prefix;
    *out=&a->fifo[a->start+(front?0:a->count)];
    a->count=total;
    return 0;
}

static DWORD input_keys(frontend_session *s,const KEY_EVENT_RECORD *keys,DWORD n)
{
    console_io_input *dst;
    DWORD err=input_space(s,n,FALSE,&dst);
    if(!err)for(DWORD i=0;i<n;i++)dst[i]=console_encode_key(&keys[i]);
    return err;
}

static const struct {unsigned slot,vk,mask;} sides[]={
    {29,VK_LCONTROL,LEFT_CTRL_PRESSED},{285,VK_RCONTROL,RIGHT_CTRL_PRESSED},
    {56,VK_LMENU,LEFT_ALT_PRESSED},{312,VK_RMENU,RIGHT_ALT_PRESSED},
    {42,VK_LSHIFT,SHIFT_PRESSED},{54,VK_RSHIFT,SHIFT_PRESSED}
};
enum { lock_bits=CAPSLOCK_ON|SCROLLLOCK_ON|NUMLOCK_ON };

/* Track what the reader has received, independently of the live KVM keys. */
static void input_track(frontend_input *a,console_io_input w)
{
    WORD scan=w.event.key.scan,vk=w.event.key.virtual_key;
    DWORD state=w.event.key.control;
    if(!scan && (!vk || vk>=256 || vk==VK_PACKET))return;
    if(scan && (!LOBYTE(scan) || (scan>255 && HIBYTE(scan)!=0xe0)))return;
    if(scan>255)state|=ENHANCED_KEY;
    unsigned slot=scan?LOBYTE(scan)+(state&ENHANCED_KEY):512+vk;
    input_press *key=&a->held[slot];
    a->reset=FALSE;a->next=0;
    a->locks=state&lock_bits;
    if(key->vk || key->scan)a->pressed--;
    *key=w.event.key.key_down?(input_press){vk,scan,w.event.key.character,(WORD)state}:(input_press){0};
    if(w.event.key.key_down)a->pressed++;
}

/* A queued reset follows typeahead. Resume the scan after a short read. */
static console_io_input input_break(frontend_input *a)
{
    input_press *held=a->held;
    while(!held[a->next].vk && !held[a->next].scan)a->next++;
    input_press key=held[a->next];held[a->next++]=(input_press){0};a->pressed--;
    DWORD flags=a->locks|(key.control&ENHANCED_KEY);
    for(unsigned i=0;i<ARRAYSIZE(sides);i++)
        if(held[sides[i].slot].scan || held[512+sides[i].vk].vk)flags|=sides[i].mask;
    if(held[512+VK_SHIFT].vk)flags|=SHIFT_PRESSED;
    flags|=held[512+VK_MENU].control&(LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED);
    flags|=held[512+VK_CONTROL].control&(LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED);
    return (console_io_input){.type=KEY_EVENT,.event.key={0,1,key.vk,key.scan,key.character,flags}};
}

static DWORD input_op(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    frontend_input *a=&s->input;
    if(q->operation==CONSOLE_IO_PREPEND_KEYS){
        DWORD n=q->state.count;
        const console_io_input *keys=(const console_io_input *)q->data;
        for(DWORD i=0;i<n;i++)
            if(keys[i].type!=KEY_EVENT || keys[i].reserved || keys[i].event.key.key_down>1)return ERROR_INVALID_DATA;
        /* Keys returned after a reset have no future physical key-up. */
        console_io_input *dst;
        DWORD err=input_space(s,n+a->reset,TRUE,&dst);
        if(err)return err;
        memcpy(dst,keys,n*sizeof *dst);
        if(a->reset)dst[n]=(console_io_input){0};
        r->state.count=n;
        return 0;
    }
    r->state.input=s->window;
    DWORD n=0;
    while(a->count && n<q->state.count){
        console_io_input w=a->fifo[a->start];
        if(!w.type && a->pressed)w=input_break(a);
        else{
            a->start++;a->count--;
            if(!w.type){a->reset=TRUE;continue;}
            if(w.type==KEY_EVENT)input_track(a,w);
        }
        memcpy(r->data+n++*sizeof w,&w,sizeof w);
    }
    if(!a->count && !ResetEvent(s->input_ready))return GetLastError();
    r->bytes=n*sizeof(console_io_input);r->state.count=n;
    return 0;
}

static DWORD input_frame(frontend_session *s,BOOL window)
{
    frontend_input *a=&s->input;
    const kvm_window_frame *f=s->frame;
    if(!f)return 0;
    a->width=(WORD)(f->graphics?f->graphics->width:8*f->text->text_columns);
    a->height=(WORD)(f->graphics?f->graphics->height:f->text->text_rows*f->text->font_height);
    BOOL enter=window && a->attached && a->width && a->height;
    if(enter==a->inside)return 0;
    console_io_input *dst;
    DWORD err=input_space(s,1,FALSE,&dst);
    if(!err){
        *dst=(console_io_input){.type=CONSOLE_INPUT_FRAME_MOUSE,.event.frame={
            .width=enter?a->width:0,.height=enter?a->height:0,.action=enter?CONSOLE_MOUSE_ENTER:CONSOLE_MOUSE_LEAVE}};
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
    console_io_input *dst;
    if(window){
        if(!a->inside)return 0;
        LONG x=e->data.mouse.delta_x,y=e->data.mouse.delta_y;
        BOOL move=x || y || twice || buttons!=last || (!h && !v);
        DWORD err=input_space(s,move+!!h+!!v,FALSE,&dst);
        if(err)return err;
        for(unsigned i=0;i<ARRAYSIZE(sides);i++)if(a->physical[sides[i].slot]==2)flags&=~sides[i].mask;
        POINT delta[]={{x,y},{h,0},{0,v}};
        BYTE action=twice && buttons?CONSOLE_MOUSE_DOUBLE:CONSOLE_MOUSE_MOVE;
        for(unsigned i=!move;i<ARRAYSIZE(delta);i++)if(!i || delta[i].x || delta[i].y)
            *dst++=(console_io_input){.type=CONSOLE_INPUT_FRAME_MOUSE,.event.frame={
                delta[i].x,delta[i].y,a->width,a->height,(WORD)(flags&511),(BYTE)buttons,i?CONSOLE_MOUSE_WHEEL:action}};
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
        *dst=(console_io_input){.type=MOUSE_EVENT,.event.mouse={
            cell.X,cell.Y,buttons|((DWORD)(h?h:v)<<16),a->controls,flags}};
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
    if(a->pressed || a->count){
        console_io_input *dst;
        if((err=input_space(s,1,FALSE,&dst)))return err;
        *dst=(console_io_input){0};
    }
    a->point_valid=a->blocked=a->buttons=a->controls=0;
    ZeroMemory(a->physical,sizeof a->physical);
    return 0;
}

static DWORD input_event(frontend_session *s,const kvm_input_event *e,BOOL window,HKL layout,DWORD flags)
{
    frontend_input *a=&s->input;
    if(e->type==KVM_EVENT_MOUSE)return input_pointer(s,e,window,flags);
    if(e->type==KVM_EVENT_INPUT_RESET)return input_reset(s);
    if(e->type!=KVM_EVENT_KEY)return 0;
    const lib_key_event *k=&e->data.key;
    if(!window){
        KEY_EVENT_RECORD key={k->pressed,k->repeat_count,k->virtual_key,k->source_scan_code,{k->utf16},k->control_state};
        a->controls=LOBYTE(k->control_state);
        return input_keys(s,&key,1);
    }
    /* Text typeahead belongs to the session across a reader change.
       A replacement graphics owner must establish its own input first. */
    BOOL blocked=!a->attached && s->frame && s->frame->graphics;
    WORD scan=k->scan_code;
    BOOL ext=!!(k->flags&LIB_KEY_FLAG_EXTENDED);
    if(scan && scan<=255){
        BYTE *held=&a->physical[scan+ext*256];
        blocked|=*held==2;
        *held=k->pressed?(blocked?2:1):0;
    }
    if(blocked)return 0;
    if(!layout || scan>255)return ERROR_INVALID_DATA;
    if(layout!=a->layout){
        DWORD err=input_flush_layout(a);
        if(err)return err;
        a->layout=layout;
    }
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
        /* KVM preserves the original VK, including NumLock-dependent keypad identity. */
        vk=k->virtual_key;
        if(vk>=VK_LSHIFT && vk<=VK_RMENU)vk=(WORD)(VK_SHIFT+(vk-VK_LSHIFT)/2);
        if(!vk || vk>255)return ERROR_INVALID_DATA;
        repeat=max(1,k->repeat_count);
        state=(flags&lock_bits)|(ext?ENHANCED_KEY:0);
        if(k->modifiers&LIB_KEY_MODIFIER_SHIFT)state|=SHIFT_PRESSED;
        for(unsigned i=0;i<4;i+=2){
            if(!(k->modifiers&(i?LIB_KEY_MODIFIER_ALT:LIB_KEY_MODIFIER_CONTROL)))continue;
            DWORD pair=sides[i].mask|sides[i+1].mask;
            for(unsigned j=i;j<=i+1;j++)if(a->physical[sides[j].slot]==1)state|=sides[j].mask;
            if(!(state&pair))state|=(flags&pair)?flags&pair:sides[i].mask;
        }
        if(k->pressed){
            BYTE map[256]={0};
            if(state&SHIFT_PRESSED)map[VK_SHIFT]=128;
            for(unsigned i=0;i<4;i++)if(state&sides[i].mask)map[sides[i].vk]=map[i<2?VK_CONTROL:VK_MENU]=128;
            map[VK_CAPITAL]=!!(state&CAPSLOCK_ON);map[vk]=128;
            n=ToUnicodeEx(vk,scan,map,text,ARRAYSIZE(text),0,layout);
            if(n<1){text[0]=0;n=1;}
        }
    }
    console_io_input *dst;
    DWORD err=input_space(s,n,FALSE,&dst);
    if(err)return err;
    for(int i=0;i<n;i++)dst[i]=(console_io_input){.type=KEY_EVENT,.event.key={
        !scan || k->pressed,repeat,i==n-1?vk:VK_PACKET,i==n-1?scan:0,text[i],state}};
    return 0;
}

static DWORD input_control(frontend_session *s,BOOL brk)
{
    if(!s->input.attached)return 0;
    KEY_EVENT_RECORD keys[4]={{TRUE,1,VK_CONTROL,29,{0},LEFT_CTRL_PRESSED},
        {TRUE,1,brk?VK_CANCEL:'C',brk?70:46,{3},LEFT_CTRL_PRESSED}};
    keys[2]=keys[1];keys[2].bKeyDown=FALSE;keys[2].uChar.UnicodeChar=0;
    keys[3]=(KEY_EVENT_RECORD){FALSE,1,VK_CONTROL,29};
    return input_keys(s,keys,4);
}

static DWORD input_begin(frontend_session *s)
{
    s->input.attached=TRUE;
    DWORD err=input_frame(s,s->window);
    s->input.attached=!err;
    return err;
}
static void input_finish(frontend_session *s)
{
    frontend_input *a=&s->input;
    ZeroMemory(a->held,sizeof a->held);a->pressed=a->next=0;a->reset=FALSE;
    a->attached=a->inside=FALSE;a->blocked=a->buttons;
    for(unsigned i=0;i<ARRAYSIZE(a->physical);i++)if(a->physical[i])a->physical[i]=2;
    DWORD end=a->start+a->count;
    a->count=0;
    for(DWORD i=a->start;i<end;i++)
        if(a->fifo[i].type<=KEY_EVENT)a->fifo[a->count++]=a->fifo[i];
    a->start=0;
    if(!a->count && s->input_ready)ResetEvent(s->input_ready);
}
static void input_dispose(frontend_session *s){free(s->input.fifo);}
