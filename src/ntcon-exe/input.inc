#include <stdlib.h>

static DWORD ntcon_exe_input_grow(void **buffer,DWORD *capacity,DWORD need,size_t stride)
{
    if(*capacity>=need)return 0;
    DWORD n=*capacity<=MAXDWORD/2?max(need,max(32u,*capacity*2)):need;
    void *p=realloc(*buffer,stride*n);
    if(!p)return ERROR_NOT_ENOUGH_MEMORY;
    *buffer=p;*capacity=n;
    return 0;
}

/* The session lock keeps the reservation private until the producer returns. */
static DWORD ntcon_exe_input_space(ntcon_exe_frontend_session *s,DWORD n,BOOL front,compat_console_io_input **out)
{
    ntcon_exe_frontend_input *a=&s->input;
    if(a->count>MAXDWORD-n)return ERROR_ARITHMETIC_OVERFLOW;
    DWORD total=a->count+n,err=ntcon_exe_input_grow((void **)&a->fifo,&a->capacity,total,sizeof(compat_console_io_input));
    if(err)return err;
    if(!a->count && !SetEvent(s->input_ready))return GetLastError();
    DWORD prefix=front?n:0;
    if(a->start<prefix || a->start-prefix>a->capacity-total){
        DWORD pos=(a->capacity-total)/2+prefix;
        memmove(a->fifo+pos,a->fifo+a->start,a->count*sizeof(compat_console_io_input));
        a->start=pos;
    }
    a->start-=prefix;
    *out=&a->fifo[a->start+(front?0:a->count)];
    a->count=total;
    return 0;
}

static DWORD ntcon_exe_input_emit(ntcon_exe_frontend_session *s,compat_console_io_input record)
{
    compat_console_io_input *dst;
    DWORD err=ntcon_exe_input_space(s,1,FALSE,&dst);
    if(!err)*dst=record;
    return err;
}

static const struct {unsigned slot,vk,mask;} ntcon_exe_sides[]={
    {29,VK_LCONTROL,LEFT_CTRL_PRESSED},{285,VK_RCONTROL,RIGHT_CTRL_PRESSED},
    {56,VK_LMENU,LEFT_ALT_PRESSED},{312,VK_RMENU,RIGHT_ALT_PRESSED},
    {42,VK_LSHIFT,SHIFT_PRESSED},{54,VK_RSHIFT,SHIFT_PRESSED}
};
enum { NTCON_EXE_LOCK_BITS=CAPSLOCK_ON|SCROLLLOCK_ON|NUMLOCK_ON };

/* Window edges carry combined modifiers. Preserve native locks and sided
   fallback for a chord already down when this reader acquired focus. */
static DWORD ntcon_exe_input_native_controls(void)
{
    BYTE state[256];
    if(!GetKeyboardState(state))return 0;
    DWORD bits=(state[VK_NUMLOCK]&1)*NUMLOCK_ON | (state[VK_SCROLL]&1)*SCROLLLOCK_ON | (state[VK_CAPITAL]&1)*CAPSLOCK_ON;
    for(unsigned i=0;i<ARRAYSIZE(ntcon_exe_sides);i++)if(state[ntcon_exe_sides[i].vk]&128)bits|=ntcon_exe_sides[i].mask;
    return bits;
}

/* Track what the reader has received, independently of the live KVM keys. */
static void ntcon_exe_input_track(ntcon_exe_frontend_input *a,compat_console_io_input w)
{
    WORD scan=w.event.key.scan,vk=w.event.key.virtual_key;
    DWORD state=w.event.key.control;
    if(!scan && (!vk || vk>=256 || vk==VK_PACKET))return;
    if(scan && (!LOBYTE(scan) || (scan>255 && HIBYTE(scan)!=0xe0)))return;
    if(scan>255)state|=ENHANCED_KEY;
    unsigned slot=scan?LOBYTE(scan)+(state&ENHANCED_KEY):512+vk;
    ntcon_exe_input_press *key=&a->held[slot];
    a->reset=FALSE;a->next=0;
    a->locks=state&NTCON_EXE_LOCK_BITS;
    if(key->vk || key->scan)a->pressed--;
    *key=w.event.key.key_down?(ntcon_exe_input_press){vk,scan,w.event.key.character,(WORD)state}:(ntcon_exe_input_press){0};
    if(w.event.key.key_down)a->pressed++;
}

/* A queued reset follows typeahead. Resume the scan after a short read. */
static compat_console_io_input ntcon_exe_input_break(ntcon_exe_frontend_input *a)
{
    ntcon_exe_input_press *held=a->held;
    while(!held[a->next].vk && !held[a->next].scan)a->next++;
    ntcon_exe_input_press key=held[a->next];held[a->next++]=(ntcon_exe_input_press){0};a->pressed--;
    DWORD flags=a->locks|(key.control&ENHANCED_KEY);
    for(unsigned i=0;i<ARRAYSIZE(ntcon_exe_sides);i++)
        if(held[ntcon_exe_sides[i].slot].scan || held[512+ntcon_exe_sides[i].vk].vk)flags|=ntcon_exe_sides[i].mask;
    if(held[512+VK_SHIFT].vk)flags|=SHIFT_PRESSED;
    flags|=held[512+VK_MENU].control&(LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED);
    flags|=held[512+VK_CONTROL].control&(LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED);
    return (compat_console_io_input){.type=KEY_EVENT,.event.key={0,1,key.vk,key.scan,key.character,flags}};
}

static DWORD ntcon_exe_input_op(ntcon_exe_frontend_session *s,const compat_console_io_request *q,compat_console_io_reply *r)
{
    ntcon_exe_frontend_input *a=&s->input;
    if(q->operation==COMPAT_CONSOLE_IO_PREPEND_KEYS){
        DWORD n=q->state.count;
        const compat_console_io_input *keys=(const compat_console_io_input *)q->data;
        for(DWORD i=0;i<n;i++)
            if(keys[i].type!=KEY_EVENT || keys[i].reserved || keys[i].event.key.key_down>1)return ERROR_INVALID_DATA;
        /* Keys returned after a reset have no future physical key-up. */
        compat_console_io_input *dst;
        DWORD err=ntcon_exe_input_space(s,n+a->reset,TRUE,&dst);
        if(err)return err;
        memcpy(dst,keys,n*sizeof *dst);
        if(a->reset)dst[n]=(compat_console_io_input){0};
        r->state.count=n;
        return 0;
    }
    r->state.input=s->window;
    DWORD n=0;
    while(a->count && n<q->state.count){
        compat_console_io_input w=a->fifo[a->start];
        if(!w.type && a->pressed)w=ntcon_exe_input_break(a);
        else{
            a->start++;a->count--;
            if(!w.type){a->reset=TRUE;continue;}
            if(w.type==KEY_EVENT)ntcon_exe_input_track(a,w);
        }
        memcpy(r->data+n++*sizeof w,&w,sizeof w);
    }
    if(!a->count && !ResetEvent(s->input_ready))return GetLastError();
    r->bytes=n*sizeof(compat_console_io_input);r->state.count=n;
    return 0;
}

static DWORD ntcon_exe_input_frame(ntcon_exe_frontend_session *s,BOOL window)
{
    ntcon_exe_frontend_input *a=&s->input;
    const kvm_types_window_frame *f=s->frame;
    if(!f)return 0;
    a->width=(WORD)(f->graphics?f->graphics->width:8*f->text->text_columns);
    a->height=(WORD)(f->graphics?f->graphics->height:f->text->text_rows*f->text->font_height);
    BOOL enter=window && a->attached && a->width && a->height;
    if(enter==a->inside)return 0;
    DWORD err=ntcon_exe_input_emit(s,(compat_console_io_input){.type=COMPAT_CONSOLE_INPUT_FRAME_MOUSE,.event.frame={
        .width=enter?a->width:0,.height=enter?a->height:0,.action=enter?CONSOLE_MOUSE_ENTER:CONSOLE_MOUSE_LEAVE}});
    if(!err)a->inside=enter;
    return err;
}

static DWORD ntcon_exe_input_pointer(ntcon_exe_frontend_session *s,const kvm_types_input_event *e,BOOL window,DWORD flags)
{
    ntcon_exe_frontend_input *a=&s->input;
    DWORD raw=e->data.mouse.buttons,buttons=raw&~a->blocked,last=a->buttons&~a->blocked;
    if(!a->attached){a->buttons=a->blocked=raw;return 0;}
    LONG h=e->data.mouse.wheel_x,v=e->data.mouse.wheel_y;
    BOOL twice=e->data.mouse.double_click;
    compat_console_io_input record;
    if(window){
        if(!a->inside)return 0;
        /* KVM flushes motion before each button or wheel edge. */
        for(unsigned i=0;i<ARRAYSIZE(ntcon_exe_sides);i++)if(a->physical[ntcon_exe_sides[i].slot]==2)flags&=~ntcon_exe_sides[i].mask;
        BYTE action=h||v?COMPAT_CONSOLE_MOUSE_WHEEL:twice && buttons?COMPAT_CONSOLE_MOUSE_DOUBLE:COMPAT_CONSOLE_MOUSE_MOVE;
        record=(compat_console_io_input){.type=COMPAT_CONSOLE_INPUT_FRAME_MOUSE,.event.frame={
            h||v?h:e->data.mouse.delta_x,h||v?v:e->data.mouse.delta_y,a->width,a->height,
            (WORD)(flags&511),(BYTE)buttons,action}};
    }else{
        COORD cell=a->point;
        SMALL_RECT view=s->grid.view;
        LONG x=e->data.mouse.absolute_x,y=e->data.mouse.absolute_y;
        if(e->data.mouse.cell_valid && x>=0 && y>=0 && x<=view.Right-view.Left && y<=view.Bottom-view.Top)
            cell=(COORD){(SHORT)(view.Left+x),(SHORT)(view.Top+y)};
        else{
            /* Outside the page only release buttons already delivered to this reader. */
            a->blocked=raw&~last;
            buttons&=last;
            if(buttons==last || !a->point_valid)return 0;
            h=v=twice=0;
        }
        flags=h?MOUSE_HWHEELED:v?MOUSE_WHEELED:twice?DOUBLE_CLICK:buttons==last?MOUSE_MOVED:0;
        record=(compat_console_io_input){.type=MOUSE_EVENT,.event.mouse={
            cell.X,cell.Y,buttons|((DWORD)(h?h:v)<<16),a->controls,flags}};
    }
    DWORD err=ntcon_exe_input_emit(s,record);
    if(err)return err;
    if(!window){a->point=(COORD){record.event.mouse.x,record.event.mouse.y};a->point_valid=TRUE;}
    a->blocked&=raw;a->buttons=raw;
    return 0;
}

static DWORD ntcon_exe_input_layout(ntcon_exe_frontend_input *a,HKL layout)
{
    if(layout==a->layout)return 0;
    WCHAR discard[16];
    if(a->layout && ToUnicodeEx(VK_SPACE,0x39,(BYTE[256]){0},discard,16,0,a->layout)<0)return ERROR_INVALID_STATE;
    a->layout=layout;
    return 0;
}

static DWORD ntcon_exe_input_reset(ntcon_exe_frontend_session *s)
{
    ntcon_exe_frontend_input *a=&s->input;
    DWORD err=ntcon_exe_input_layout(a,NULL);
    if(!err && a->buttons)err=ntcon_exe_input_pointer(s,&(kvm_types_input_event){0},a->inside,0);
    if(err)return err;
    if((a->pressed || a->count) && (err=ntcon_exe_input_emit(s,(compat_console_io_input){0})))return err;
    a->point_valid=a->blocked=a->buttons=a->controls=0;
    ZeroMemory(a->physical,sizeof a->physical);
    return 0;
}

static DWORD ntcon_exe_input_event(ntcon_exe_frontend_session *s,const kvm_types_input_event *e,BOOL window,HKL layout,DWORD flags)
{
    ntcon_exe_frontend_input *a=&s->input;
    if(e->type==KVM_TYPES_EVENT_MOUSE)return ntcon_exe_input_pointer(s,e,window,flags);
    if(e->type==KVM_TYPES_EVENT_INPUT_RESET)return ntcon_exe_input_reset(s);
    if(e->type!=KVM_TYPES_EVENT_KEY)return 0;
    const lib_key_event *k=&e->data.key;
    if(!window){
        a->controls=LOBYTE(k->control_state);
        return ntcon_exe_input_emit(s,(compat_console_io_input){.type=KEY_EVENT,.event.key={
            !!k->pressed,k->repeat_count,k->virtual_key,k->source_scan_code,k->utf16,k->control_state}});
    }
    /* Text typeahead belongs to the session across a reader change.
       A replacement graphics owner must establish its own input first. */
    BOOL blocked=!a->attached && s->frame && s->frame->graphics;
    WORD scan=k->scan_code;
    BOOL ext=!!(k->flags&LIB_KEY_FLAG_EXTENDED);
    if(scan && scan<=255){
        BYTE *held=&a->physical[scan+ext*256];
        if(*held)blocked=*held==2;
        *held=k->pressed?(blocked?2:1):0;
    }
    if(blocked)return 0;
    if(!layout || scan>255)return ERROR_INVALID_DATA;
    DWORD err=ntcon_exe_input_layout(a,layout);
    if(err)return err;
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
        state=(flags&NTCON_EXE_LOCK_BITS)|(ext?ENHANCED_KEY:0);
        if(k->modifiers&LIB_KEY_MODIFIER_SHIFT)state|=SHIFT_PRESSED;
        for(unsigned i=0;i<4;i+=2){
            if(!(k->modifiers&(i?LIB_KEY_MODIFIER_ALT:LIB_KEY_MODIFIER_CONTROL)))continue;
            DWORD pair=ntcon_exe_sides[i].mask|ntcon_exe_sides[i+1].mask;
            for(unsigned j=i;j<=i+1;j++)if(a->physical[ntcon_exe_sides[j].slot]==1)state|=ntcon_exe_sides[j].mask;
            if(!(state&pair))state|=(flags&pair)?flags&pair:ntcon_exe_sides[i].mask;
        }
        if(k->pressed){
            BYTE map[256]={0};
            if(state&SHIFT_PRESSED)map[VK_SHIFT]=128;
            for(unsigned i=0;i<4;i++)if(state&ntcon_exe_sides[i].mask)map[ntcon_exe_sides[i].vk]=map[i<2?VK_CONTROL:VK_MENU]=128;
            map[VK_CAPITAL]=!!(state&CAPSLOCK_ON);map[vk]=128;
            n=ToUnicodeEx(vk,scan,map,text,ARRAYSIZE(text),0,layout);
            if(n<1){text[0]=0;n=1;}
        }
    }
    compat_console_io_input *dst;
    err=ntcon_exe_input_space(s,n,FALSE,&dst);
    if(err)return err;
    for(int i=0;i<n;i++)dst[i]=(compat_console_io_input){.type=KEY_EVENT,.event.key={
        !scan || k->pressed,repeat,i==n-1?vk:VK_PACKET,i==n-1?scan:0,text[i],state}};
    return 0;
}

static DWORD ntcon_exe_input_control(ntcon_exe_frontend_session *s,BOOL brk)
{
    if(!s->input.attached)return 0;
    compat_console_io_input *keys;
    DWORD err=ntcon_exe_input_space(s,4,FALSE,&keys);
    if(err)return err;
    keys[0]=(compat_console_io_input){.type=KEY_EVENT,.event.key={1,1,VK_CONTROL,29,0,LEFT_CTRL_PRESSED}};
    keys[1]=(compat_console_io_input){.type=KEY_EVENT,.event.key={1,1,brk?VK_CANCEL:'C',brk?70:46,3,LEFT_CTRL_PRESSED}};
    keys[2]=keys[1];keys[2].event.key.key_down=keys[2].event.key.character=0;
    keys[3]=(compat_console_io_input){.type=KEY_EVENT,.event.key={0,1,VK_CONTROL,29}};
    return 0;
}

static DWORD ntcon_exe_input_begin(ntcon_exe_frontend_session *s)
{
    s->input.attached=TRUE;
    DWORD err=ntcon_exe_input_frame(s,s->window);
    s->input.attached=!err;
    return err;
}
static void ntcon_exe_input_finish(ntcon_exe_frontend_session *s)
{
    ntcon_exe_frontend_input *a=&s->input;
    ZeroMemory(a->held,sizeof a->held);a->pressed=a->next=0;a->reset=FALSE;
    a->attached=a->inside=FALSE;a->blocked=a->buttons;
    for(unsigned i=0;i<ARRAYSIZE(a->physical);i++)if(a->physical[i])a->physical[i]=2;
    DWORD end=a->start+a->count;
    a->count=0;
    for(DWORD i=a->start;i<end;i++){
        compat_console_io_input w=a->fifo[i];
        if(w.type>KEY_EVENT)continue;
        a->fifo[a->count++]=w;
        /* A pending make transfers ownership of its physical break too. */
        if(w.type==KEY_EVENT && w.event.key.key_down && w.event.key.scan){
            unsigned slot=LOBYTE(w.event.key.scan)+(w.event.key.control&ENHANCED_KEY);
            if(a->physical[slot])a->physical[slot]=1;
        }
    }
    a->start=0;
    if(!a->count && s->input_ready)ResetEvent(s->input_ready);
}
static void ntcon_exe_input_dispose(ntcon_exe_frontend_session *s){free(s->input.fifo);}
