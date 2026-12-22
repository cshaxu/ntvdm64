#include "window_keyboard.h"

typedef frontend_window_keyboard_state keyboard;
enum { LOCKS=CAPSLOCK_ON|NUMLOCK_ON|SCROLLLOCK_ON, CTRL=LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED,
    ALT=LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED };

void frontend_console_keys_init(frontend_console_keys *keys)
{
    static const kvm_hotkey_registry caf={{{'F',BASE_KEY_MODIFIER_CONTROL|BASE_KEY_MODIFIER_ALT,"window"}},1};
    kvm_hotkey_matcher_initialize(&keys->matcher,&caf);
}
/* Only Ctrl and Alt makes can outlive a console read. Preserve all native
 * fields, including repeat count and text, when the matcher replays them. */
static INPUT_RECORD *pending(frontend_console_batch *b,const kvm_input_event *e)
{
    base_key vk=e->data.key.key;
    if(vk!=BASE_KEY_CONTROL && vk!=BASE_KEY_ALT) return NULL;
    return b->keys->pending+2*(vk==BASE_KEY_ALT)+!!(e->data.key.flags&BASE_KEY_FLAG_EXTENDED);
}
static lib_bool forward(void *ctx,const kvm_input_event *e)
{
    frontend_console_batch *b=ctx;
    if(e->type==KVM_EVENT_HOTKEY) b->window=TRUE;
    else {
        INPUT_RECORD *saved=pending(b,e);
        *b->next++=saved && e->data.key.pressed ? *saved : *b->current;
    }
    return LIB_TRUE;
}
DWORD frontend_console_key(frontend_console_batch *b,const INPUT_RECORD *record)
{
    const KEY_EVENT_RECORD *k=&record->Event.KeyEvent;
    DWORD state=k->dwControlKeyState;
    WORD vk=k->wVirtualKeyCode;
    kvm_input_event e={.type=KVM_EVENT_KEY};
    e.data.key.pressed=!!k->bKeyDown;
    e.data.key.modifiers=((state&CTRL)?BASE_KEY_MODIFIER_CONTROL:0) |
        ((state&ALT)?BASE_KEY_MODIFIER_ALT:0) | ((state&SHIFT_PRESSED)?BASE_KEY_MODIFIER_SHIFT:0);
    if((state&ENHANCED_KEY) || HIBYTE(k->wVirtualScanCode)==0xe0 || vk==VK_RCONTROL || vk==VK_RMENU)
        e.data.key.flags=BASE_KEY_FLAG_EXTENDED;
    if(vk==VK_CONTROL || vk==VK_LCONTROL || vk==VK_RCONTROL) e.data.key.key=BASE_KEY_CONTROL;
    else if(vk==VK_MENU || vk==VK_LMENU || vk==VK_RMENU) e.data.key.key=BASE_KEY_ALT;
    else {
        e.data.key.key=vk;
        e.data.key.scan_code=LOBYTE(k->wVirtualScanCode);
    }
    b->current=record;
    INPUT_RECORD *save=pending(b,&e);
    if(save && k->bKeyDown) *save=*record;
    return kvm_hotkey_matcher_submit(&b->keys->matcher,&e,forward,b,LIB_TRUE) ? 0 : ERROR_NOT_ENOUGH_MEMORY;
}

static BOOL reject(DWORD error) { SetLastError(error); return FALSE; }
BOOL frontend_keyboard_key_identity(const KEY_EVENT_RECORD *k,unsigned *id)
{
    if(!k || !id) return FALSE;
    unsigned scan=k->wVirtualScanCode;
    if(!scan) {
        if(!k->wVirtualKeyCode || k->wVirtualKeyCode>255) return FALSE;
        *id=512+k->wVirtualKeyCode;
    } else {
        if(!LOBYTE(scan) || (HIBYTE(scan) && HIBYTE(scan)!=0xe0)) return FALSE;
        *id=LOBYTE(scan)+((HIBYTE(scan) || (k->dwControlKeyState&ENHANCED_KEY)) ? 256 : 0);
    }
    return TRUE;
}
BOOL frontend_keyboard_accept_record(keyboard *s,lib_u64 source,const KEY_EVENT_RECORD *k)
{
    if(!s || !k || !source) return reject(ERROR_INVALID_PARAMETER);
    if(s->releasing || (s->source_identity && s->source_identity!=source)) return reject(ERROR_INVALID_STATE);
    if(k->wVirtualScanCode || k->wVirtualKeyCode!=VK_PACKET) {
        unsigned id;
        if(!frontend_keyboard_key_identity(k,&id)) return reject(ERROR_INVALID_DATA);
        s->held_count+=!!k->bKeyDown-!!s->held[id].bKeyDown;
        s->held[id]=k->bKeyDown ? *k : (KEY_EVENT_RECORD){0};
    }
    s->locks=k->dwControlKeyState&LOCKS;
    s->source_identity=source;
    return TRUE;
}
static BOOL scalar(unsigned value)
{ return value && value<=0x10ffff && (value<0xd800 || value>0xdfff); }
BOOL frontend_window_keyboard_record(const kvm_input_event *e,DWORD state,HKL layout,INPUT_RECORD *r)
{
    if(!e || !r) return reject(ERROR_INVALID_PARAMETER);
    *r=(INPUT_RECORD){0};
    KEY_EVENT_RECORD *k=&r->Event.KeyEvent;
    k->dwControlKeyState=state&255;
    k->wRepeatCount=1;
    if(e->type==KVM_EVENT_TEXT) {
        unsigned ch=e->data.text.scalar;
        if(!scalar(ch) || ch>65535) return reject(ERROR_NO_UNICODE_TRANSLATION);
        k->wVirtualKeyCode=VK_PACKET;
        k->uChar.UnicodeChar=(WCHAR)ch;
        k->bKeyDown=TRUE;
    } else if(e->type==KVM_EVENT_KEY) {
        static const struct { base_key key; WORD vk; } special[]={
            {BASE_KEY_CONTROL,VK_CONTROL},{BASE_KEY_ALT,VK_MENU},{BASE_KEY_SHIFT,VK_SHIFT},
            {BASE_KEY_PAUSE,VK_PAUSE},{BASE_KEY_BREAK,VK_CANCEL},{BASE_KEY_PRINT_SCREEN,VK_SNAPSHOT}};
        WORD scan=e->data.key.scan_code;
        if(!scan || scan>255) return reject(ERROR_INVALID_DATA);
        k->bKeyDown=e->data.key.pressed!=0;
        k->wVirtualScanCode=scan;
        if(e->data.key.flags&BASE_KEY_FLAG_EXTENDED) {
            k->dwControlKeyState|=ENHANCED_KEY;
            scan|=0xe000;
        }
        k->wVirtualKeyCode=(WORD)MapVirtualKeyExW(scan,MAPVK_VSC_TO_VK_EX,layout);
        for(unsigned i=0;i<ARRAYSIZE(special);i++)
            if(special[i].key==e->data.key.key) k->wVirtualKeyCode=special[i].vk;
        if(!k->wVirtualKeyCode) return reject(ERROR_INVALID_DATA);
    } else return reject(ERROR_NOT_SUPPORTED);
    r->EventType=KEY_EVENT;
    return TRUE;
}

static const struct { WORD scan, vk, bit; } modifiers[]={
    {0x1d,VK_LCONTROL,LEFT_CTRL_PRESSED},{0x11d,VK_RCONTROL,RIGHT_CTRL_PRESSED},
    {0x38,VK_LMENU,LEFT_ALT_PRESSED},{0x138,VK_RMENU,RIGHT_ALT_PRESSED},
    {0x2a,VK_LSHIFT,SHIFT_PRESSED},{0x36,VK_RSHIFT,SHIFT_PRESSED}};
BOOL frontend_window_keyboard_accept(keyboard *s,const kvm_input_event *e,DWORD native,HKL layout,INPUT_RECORD *r)
{
    if(!s || !e || !e->source_identity) return reject(ERROR_INVALID_PARAMETER);
    if(!frontend_window_keyboard_record(e,native,layout,r)) return FALSE;
    if(e->type==KVM_EVENT_KEY) {
        KEY_EVENT_RECORD *k=&r->Event.KeyEvent;
        unsigned changed=k->wVirtualScanCode+((k->dwControlKeyState&ENHANCED_KEY)?256:0);
        unsigned mods=e->data.key.modifiers,held=0;
        for(unsigned i=0;i<4;i++) {
            WORD id=modifiers[i].scan;
            if(id==changed ? k->bKeyDown : s->held[id].bKeyDown) held|=modifiers[i].bit;
        }
        /* A synthetic chord owns its modifiers. Use the UI snapshot only for
         * sides already held when this window received focus. */
        DWORD control=k->dwControlKeyState&(LOCKS|ENHANCED_KEY);
        if(mods&BASE_KEY_MODIFIER_SHIFT) control|=SHIFT_PRESSED;
        if(!(held&CTRL)) held|=native&CTRL;
        if(!(held&ALT)) held|=native&ALT;
        if(mods&BASE_KEY_MODIFIER_CONTROL) control|=(held&CTRL) ? held&CTRL : LEFT_CTRL_PRESSED;
        if(mods&BASE_KEY_MODIFIER_ALT) control|=(held&ALT) ? held&ALT : LEFT_ALT_PRESSED;
        k->dwControlKeyState=control;
    }
    return frontend_keyboard_accept_record(s,e->source_identity,&r->Event.KeyEvent);
}
void frontend_window_keyboard_release_begin(keyboard *s,BOOL retire)
{
    s->releasing=TRUE;
    s->retiring|=retire;
}
BOOL frontend_window_keyboard_release_next(keyboard *s,INPUT_RECORD *r)
{
    if(!s || !r) return reject(ERROR_INVALID_PARAMETER);
    *r=(INPUT_RECORD){0};
    if(!s->releasing) return reject(ERROR_NO_DATA);
    for(unsigned id=0;id<ARRAYSIZE(s->held);id++) if(s->held[id].bKeyDown) {
        KEY_EVENT_RECORD k=s->held[id];
        s->held[id]=(KEY_EVENT_RECORD){0};
        --s->held_count;
        k.bKeyDown=FALSE;
        k.wRepeatCount=1;
        DWORD state=s->locks|(id>=256 && id<512 ? ENHANCED_KEY : k.dwControlKeyState&ENHANCED_KEY);
        const KEY_EVENT_RECORD *vk=s->held+512;
        for(unsigned i=0;i<ARRAYSIZE(modifiers);i++)
            if(s->held[modifiers[i].scan].bKeyDown || vk[modifiers[i].vk].bKeyDown) state|=modifiers[i].bit;
        state|=(vk[VK_CONTROL].dwControlKeyState&CTRL)|(vk[VK_MENU].dwControlKeyState&ALT);
        if(vk[VK_SHIFT].bKeyDown) state|=SHIFT_PRESSED;
        k.dwControlKeyState=state;
        r->EventType=KEY_EVENT;
        r->Event.KeyEvent=k;
        return TRUE;
    }
    if(s->retiring) s->source_identity=0;
    s->retiring=s->releasing=FALSE;
    return reject(ERROR_NO_DATA);
}

DWORD frontend_console_keyboard_reset(frontend_console_keyboard *s)
{
    BYTE keys[256]={0};
    WCHAR discarded[FRONTEND_CONSOLE_KEY_RECORDS];
    if(!s) return ERROR_INVALID_PARAMETER;
    if(s->thread && s->thread!=GetCurrentThreadId()) return ERROR_INVALID_THREAD_ID;
    if(s->layout && ToUnicodeEx(VK_SPACE,MapVirtualKeyExW(VK_SPACE,MAPVK_VK_TO_VSC,s->layout),
        keys,discarded,ARRAYSIZE(discarded),0,s->layout)<0) return ERROR_INVALID_STATE;
    *s=(frontend_console_keyboard){0};
    return 0;
}
DWORD frontend_console_keyboard_records(frontend_console_keyboard *s,const kvm_input_event *e,
    const INPUT_RECORD *physical,HKL layout,INPUT_RECORD *out,DWORD *count)
{
    WCHAR text[FRONTEND_CONSOLE_KEY_RECORDS]={0};
    int n=1;
    if(!s || !e || !layout || !out || !physical || !count) return ERROR_INVALID_PARAMETER;
    *count=0;
    if(s->thread && s->thread!=GetCurrentThreadId()) return ERROR_INVALID_THREAD_ID;
    if(s->layout && s->layout!=layout) {
        DWORD error=frontend_console_keyboard_reset(s);
        if(error) return error;
    }
    if(e->type==KVM_EVENT_TEXT) {
        unsigned ch=e->data.text.scalar;
        if(!scalar(ch)) return ERROR_NO_UNICODE_TRANSLATION;
        if(ch<=65535) text[0]=(WCHAR)ch;
        else {
            text[0]=(WCHAR)(0xd800+((ch-65536)>>10));
            text[1]=(WCHAR)(0xdc00+(ch&1023));
            n=2;
        }
    } else {
        const KEY_EVENT_RECORD *k=&physical->Event.KeyEvent;
        if(e->type!=KVM_EVENT_KEY || physical->EventType!=KEY_EVENT || k->wVirtualKeyCode>255)
            return ERROR_INVALID_PARAMETER;
        *s=(frontend_console_keyboard){layout,GetCurrentThreadId()};
        if(k->bKeyDown) {
            BYTE keys[256]={0};
            DWORD state=k->dwControlKeyState;
            keys[VK_CAPITAL]=!!(state&CAPSLOCK_ON);
            for(unsigned i=0;i<4;i++) if(state&modifiers[i].bit)
                keys[modifiers[i].vk]=keys[i<2?VK_CONTROL:VK_MENU]=128;
            if(state&SHIFT_PRESSED) keys[VK_SHIFT]=128;
            keys[k->wVirtualKeyCode]=128;
            n=ToUnicodeEx(k->wVirtualKeyCode,k->wVirtualScanCode,keys,text,ARRAYSIZE(text),0,layout);
            if(n>FRONTEND_CONSOLE_KEY_RECORDS) return ERROR_INSUFFICIENT_BUFFER;
            if(n<=0) { text[0]=0; n=1; }
        }
    }
    /* A dead-key prefix is character-only. Exactly one trailing physical
     * record retains the original scan for DOS and cooked typeahead. */
    for(int i=0;i<n;i++) {
        out[i]=e->type==KVM_EVENT_TEXT ? (INPUT_RECORD){KEY_EVENT,{.KeyEvent={TRUE,1}}} : *physical;
        KEY_EVENT_RECORD *k=&out[i].Event.KeyEvent;
        k->uChar.UnicodeChar=text[i];
        if(e->type==KVM_EVENT_TEXT || i+1<n) {
            k->wVirtualKeyCode=VK_PACKET;
            k->wVirtualScanCode=0;
        }
    }
    *count=n;
    return 0;
}
DWORD frontend_keyboard_dispatch(frontend_keyboard_delivery *d,const frontend_window_input *in,
    frontend_keyboard_sink send,void *ctx)
{
    if(!d || !in || !send) return ERROR_INVALID_PARAMETER;
    const kvm_input_event *e=&in->event;
    keyboard next=d->physical;
    INPUT_RECORD key={0},batch[FRONTEND_CONSOLE_KEY_RECORDS];
    DWORD count,error;
    BOOL stale=next.source_identity && e->source_identity!=next.source_identity;
    if(e->type==KVM_EVENT_SOURCE_RETIRED || e->type==KVM_EVENT_INPUT_RESET) {
        if(stale) return 0;
        frontend_window_keyboard_release_begin(&next,e->type==KVM_EVENT_SOURCE_RETIRED);
        while(frontend_window_keyboard_release_next(&next,&key)) {
            error=send(ctx,&key,1);
            if(error) return error;
            d->physical=next;
        }
        if(GetLastError()!=ERROR_NO_DATA) return GetLastError();
        d->physical=next;
        return frontend_console_keyboard_reset(&d->console_records);
    }
    if(e->type==KVM_EVENT_TEXT) {
        if(stale || !e->source_identity || next.releasing) return ERROR_INVALID_STATE;
        next.source_identity=e->source_identity;
    } else if(e->type==KVM_EVENT_KEY) {
        if(!frontend_window_keyboard_accept(&next,e,in->control_state,in->keyboard_layout,&key)) return GetLastError();
    } else return 0;
    error=frontend_console_keyboard_records(&d->console_records,e,&key,in->keyboard_layout,batch,&count);
    if(!error) error=send(ctx,batch,count);
    if(!error) d->physical=next;
    return error;
}
