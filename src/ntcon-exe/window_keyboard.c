#include "window_keyboard.h"

#define KEY_LOCK_BITS (CAPSLOCK_ON | NUMLOCK_ON | SCROLLLOCK_ON)

BOOL frontend_keyboard_key_identity(const KEY_EVENT_RECORD *key,unsigned *identity)
{
    unsigned scan;
    if(!key || !identity)return FALSE;
    scan=key->wVirtualScanCode;
    if(!scan) {
        if(!key->wVirtualKeyCode || key->wVirtualKeyCode>255)return FALSE;
        *identity=512u+key->wVirtualKeyCode;
        return TRUE;
    }
    if((scan&255u)==0u || (scan>255u && (scan&0xff00u)!=0xe000u))return FALSE;
    *identity=(scan&255u) | ((scan>255u || (key->dwControlKeyState&ENHANCED_KEY)) ? 256u : 0u);
    return TRUE;
}

void frontend_console_keys_init(frontend_console_keys *keys)
{
    static const kvm_hotkey_registry shortcuts = {
        {{'F', BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT, "window"}}, 1
    };
    kvm_hotkey_matcher_initialize(&keys->matcher, &shortcuts);
}

static INPUT_RECORD *console_modifier(frontend_console_keys *keys,const kvm_input_event *event)
{
    base_key key = event->data.key.key;
    if (key != BASE_KEY_CONTROL && key != BASE_KEY_ALT) return NULL;
    return &keys->modifiers[key == BASE_KEY_ALT][event->data.key.flags == BASE_KEY_FLAG_EXTENDED];
}

static lib_bool console_emit(void *context,const kvm_input_event *event)
{
    frontend_console_batch *batch = context;
    if (event->type == KVM_EVENT_HOTKEY) {
        batch->window = TRUE;
    } else {
        INPUT_RECORD *saved = console_modifier(batch->keys, event);
        *batch->next++ = saved && event->data.key.pressed ? *saved : *batch->current;
    }
    return LIB_TRUE;
}

DWORD frontend_console_key(frontend_console_batch *batch,const INPUT_RECORD *record)
{
    const KEY_EVENT_RECORD *key = &record->Event.KeyEvent;
    DWORD state = key->dwControlKeyState;
    kvm_input_event event = {0};
    INPUT_RECORD *saved;

    event.type = KVM_EVENT_KEY;
    event.data.key.pressed = key->bKeyDown != 0;
    if (state & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) event.data.key.modifiers |= BASE_KEY_MODIFIER_CONTROL;
    if (state & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED)) event.data.key.modifiers |= BASE_KEY_MODIFIER_ALT;
    if (state & SHIFT_PRESSED) event.data.key.modifiers |= BASE_KEY_MODIFIER_SHIFT;
    if ((state & ENHANCED_KEY) || (key->wVirtualScanCode >> 8) == 0xe0 ||
        key->wVirtualKeyCode == VK_RCONTROL || key->wVirtualKeyCode == VK_RMENU)
        event.data.key.flags = BASE_KEY_FLAG_EXTENDED;

    /* Match modifiers by identity and side even for scan-less Console input. */
    switch (key->wVirtualKeyCode) {
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL: event.data.key.key = BASE_KEY_CONTROL; break;
    case VK_MENU: case VK_LMENU: case VK_RMENU: event.data.key.key = BASE_KEY_ALT; break;
    default:
        event.data.key.key = key->wVirtualKeyCode;
        event.data.key.scan_code = key->wVirtualScanCode & 0xff;
    }
    saved = console_modifier(batch->keys, &event);
    if (saved && key->bKeyDown) *saved = *record;
    batch->current = record;
    return kvm_hotkey_matcher_submit(&batch->keys->matcher, &event, console_emit, batch, LIB_TRUE)
        ? ERROR_SUCCESS : ERROR_NOT_ENOUGH_MEMORY;
}

DWORD frontend_keyboard_dispatch(frontend_keyboard_delivery *delivery,
    const frontend_window_input *input,frontend_keyboard_sink sink,void *context)
{
    frontend_window_keyboard_state next;
    INPUT_RECORD physical={0},records[FRONTEND_CONSOLE_KEY_RECORDS];DWORD count=1,error;
    const kvm_input_event *event;
    if(!delivery || !input || !sink)return ERROR_INVALID_PARAMETER;
    event=&input->event;next=delivery->physical;
    if(event->type==KVM_EVENT_SOURCE_RETIRED || event->type==KVM_EVENT_INPUT_RESET) {
        if(next.source_identity && next.source_identity!=event->source_identity)return ERROR_SUCCESS;
        frontend_window_keyboard_release_begin(&next,event->type==KVM_EVENT_SOURCE_RETIRED);
        while(frontend_window_keyboard_release_next(&next,&physical)) {
            error=sink(context,&physical,1);if(error)return error;
            delivery->physical=next;
        }
        if(GetLastError()!=ERROR_NO_DATA)return GetLastError();
        delivery->physical=next;
        return frontend_console_keyboard_reset(&delivery->console_records);
    }
    if(event->type!=KVM_EVENT_KEY && event->type!=KVM_EVENT_TEXT)return ERROR_SUCCESS;
    if(event->type==KVM_EVENT_TEXT) {
        if(!event->source_identity || next.releasing ||
            (next.source_identity && next.source_identity!=event->source_identity))
            return ERROR_INVALID_STATE;
        next.source_identity=event->source_identity;
    } else if(!frontend_window_keyboard_accept(&next,event,input->control_state,input->keyboard_layout,&physical))
        return GetLastError();
    {
        /* Original ntcon/HandleKeyEvent supplies character-bearing records
         * even to VDM. ReturnUnusedKeyEvents may give those records back to
         * a native reader, which cannot reconstruct text from scans alone. */
        error=frontend_console_keyboard_records(&delivery->console_records,event,&physical,input->keyboard_layout,records,&count);
        if(error)return error;
    }
    error=sink(context,records,count);
    if(!error)delivery->physical=next;
    return error;
}

DWORD frontend_console_keyboard_reset(frontend_console_keyboard *state)
{
    BYTE keys[256]={0};WCHAR text[FRONTEND_CONSOLE_KEY_RECORDS];
    if(!state)return ERROR_INVALID_PARAMETER;
    if(state->thread && state->thread!=GetCurrentThreadId())return ERROR_INVALID_THREAD_ID;
    if(state->layout) {
        /* Consume a pending dead key in this owner's translation state only.
         * No synthesized space is sent to either the guest or native Console. */
        if(ToUnicodeEx(VK_SPACE,MapVirtualKeyExW(VK_SPACE,MAPVK_VK_TO_VSC,state->layout),
            keys,text,ARRAYSIZE(text),0,state->layout)<0)return ERROR_INVALID_STATE;
    }
    ZeroMemory(state,sizeof(*state));
    return ERROR_SUCCESS;
}

DWORD frontend_console_keyboard_records(frontend_console_keyboard *state,
    const kvm_input_event *event,const INPUT_RECORD *physical,HKL layout,
    INPUT_RECORD records[FRONTEND_CONSOLE_KEY_RECORDS],DWORD *count)
{
    BYTE keys[256]={0};WCHAR text[FRONTEND_CONSOLE_KEY_RECORDS];
    DWORD control,error,i;int length;
    if(!state || !event || !physical || !layout || !records || !count)return ERROR_INVALID_PARAMETER;
    *count=0;
    if(state->thread && state->thread!=GetCurrentThreadId())return ERROR_INVALID_THREAD_ID;
    if(state->layout && state->layout!=layout) {
        error=frontend_console_keyboard_reset(state);if(error)return error;
    }
    if(event->type==KVM_EVENT_TEXT) {
        DWORD scalar=event->data.text.scalar;
        if(!scalar || scalar>0x10ffff || (scalar>=0xd800 && scalar<=0xdfff))return ERROR_NO_UNICODE_TRANSLATION;
        ZeroMemory(records,2*sizeof(*records));
        records[0].EventType=KEY_EVENT;records[0].Event.KeyEvent.bKeyDown=TRUE;
        records[0].Event.KeyEvent.wRepeatCount=1;records[0].Event.KeyEvent.wVirtualKeyCode=VK_PACKET;
        if(scalar<=0xffff) { records[0].Event.KeyEvent.uChar.UnicodeChar=(WCHAR)scalar;*count=1; }
        else {
            scalar-=0x10000;records[1]=records[0];
            records[0].Event.KeyEvent.uChar.UnicodeChar=(WCHAR)(0xd800+(scalar>>10));
            records[1].Event.KeyEvent.uChar.UnicodeChar=(WCHAR)(0xdc00+(scalar&1023));*count=2;
        }
        return ERROR_SUCCESS;
    }
    if(event->type!=KVM_EVENT_KEY || physical->EventType!=KEY_EVENT ||
        physical->Event.KeyEvent.wVirtualKeyCode>255)return ERROR_INVALID_PARAMETER;
    state->layout=layout;state->thread=GetCurrentThreadId();
    records[0]=*physical;records[0].Event.KeyEvent.uChar.UnicodeChar=0;
    *count=1;
    if(!physical->Event.KeyEvent.bKeyDown)return ERROR_SUCCESS;
    control=physical->Event.KeyEvent.dwControlKeyState;
    keys[physical->Event.KeyEvent.wVirtualKeyCode]=0x80;
    if(control&SHIFT_PRESSED)keys[VK_SHIFT]=0x80;
    if(control&LEFT_CTRL_PRESSED)keys[VK_LCONTROL]=keys[VK_CONTROL]=0x80;
    if(control&RIGHT_CTRL_PRESSED)keys[VK_RCONTROL]=keys[VK_CONTROL]=0x80;
    if(control&LEFT_ALT_PRESSED)keys[VK_LMENU]=keys[VK_MENU]=0x80;
    if(control&RIGHT_ALT_PRESSED)keys[VK_RMENU]=keys[VK_MENU]=0x80;
    if(control&CAPSLOCK_ON)keys[VK_CAPITAL]=1;
    length=ToUnicodeEx(physical->Event.KeyEvent.wVirtualKeyCode,
        physical->Event.KeyEvent.wVirtualScanCode,keys,text,ARRAYSIZE(text),0,layout);
    if(length>FRONTEND_CONSOLE_KEY_RECORDS)return ERROR_INSUFFICIENT_BUFFER;
    if(length>0) {
        for(i=0;i<(DWORD)length;++i) {
            records[i]=*physical;records[i].Event.KeyEvent.uChar.UnicodeChar=text[i];
            /* OpenNT keyconv.c marks all but the last character of one
             * translation FAKE_KEYSTROKE; ntcon clears their scan. VK_PACKET
             * retains that character-only identity at our copied boundary. */
            if(i+1u<(DWORD)length) {
                records[i].Event.KeyEvent.wVirtualScanCode=0;
                records[i].Event.KeyEvent.wVirtualKeyCode=VK_PACKET;
            }
        }
        *count=(DWORD)length;
    }
    return ERROR_SUCCESS;
}

static BOOL prospective_down(const frontend_window_keyboard_state *state,
    unsigned scan, unsigned changed, BOOL down)
{
    return scan == changed ? down : state->held[scan].bKeyDown;
}

static DWORD delivered_modifiers(const frontend_window_keyboard_state *state,
    const kvm_input_event *event, DWORD native)
{
    unsigned changed = event->data.key.scan_code |
        ((event->data.key.flags & BASE_KEY_FLAG_EXTENDED) ? 256u : 0u);
    BOOL down = event->data.key.pressed != 0;
    DWORD result = native & KEY_LOCK_BITS, sides;
    /* kvm-base can emit a synthetic physical chord for WM_CHAR. Its modifier
     * facts, not the physical host state, govern that chord. Preserve side
     * identity from delivered scans, using the UI snapshot only when no scan
     * established it (for example a modifier already held on focus entry). */
    if (event->data.key.modifiers & BASE_KEY_MODIFIER_CONTROL) {
        sides = (prospective_down(state, 0x1d, changed, down) ? LEFT_CTRL_PRESSED : 0) |
            (prospective_down(state, 0x11d, changed, down) ? RIGHT_CTRL_PRESSED : 0);
        if (!sides) sides = native & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED);
        result |= sides ? sides : LEFT_CTRL_PRESSED;
    }
    if (event->data.key.modifiers & BASE_KEY_MODIFIER_ALT) {
        sides = (prospective_down(state, 0x38, changed, down) ? LEFT_ALT_PRESSED : 0) |
            (prospective_down(state, 0x138, changed, down) ? RIGHT_ALT_PRESSED : 0);
        if (!sides) sides = native & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED);
        result |= sides ? sides : LEFT_ALT_PRESSED;
    }
    if (event->data.key.modifiers & BASE_KEY_MODIFIER_SHIFT) result |= SHIFT_PRESSED;
    return result;
}

BOOL frontend_window_keyboard_record(const kvm_input_event *event,
    DWORD control_state, HKL layout, INPUT_RECORD *record)
{
    KEY_EVENT_RECORD *key;
    UINT scan, vk;
    if (!event || !record) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    ZeroMemory(record, sizeof(*record));
    key = &record->Event.KeyEvent;
    key->wRepeatCount = 1;
    key->dwControlKeyState = control_state & (RIGHT_ALT_PRESSED | LEFT_ALT_PRESSED |
        RIGHT_CTRL_PRESSED | LEFT_CTRL_PRESSED | SHIFT_PRESSED | NUMLOCK_ON |
        SCROLLLOCK_ON | CAPSLOCK_ON);
    if (event->type == KVM_EVENT_TEXT) {
        /* Original nt_rdp_normalize_key consumes one representable WCHAR.
         * Do not truncate supplementary scalars into unrelated DOS keys. */
        if (!event->data.text.scalar || event->data.text.scalar > 0xffffu ||
            (event->data.text.scalar >= 0xd800u && event->data.text.scalar <= 0xdfffu)) {
            SetLastError(ERROR_NO_UNICODE_TRANSLATION); return FALSE;
        }
        key->bKeyDown = TRUE;
        key->wVirtualKeyCode = VK_PACKET;
        key->uChar.UnicodeChar = (WCHAR)event->data.text.scalar;
    } else if (event->type == KVM_EVENT_KEY) {
        scan = event->data.key.scan_code;
        if (!scan || scan > 0xffu) { SetLastError(ERROR_INVALID_DATA); return FALSE; }
        if (event->data.key.flags & BASE_KEY_FLAG_EXTENDED) {
            scan |= 0xe000u;
            key->dwControlKeyState |= ENHANCED_KEY;
        }
        vk = MapVirtualKeyExW(scan, MAPVK_VSC_TO_VK_EX, layout);
        /* The original nt_event special cases use generic modifier VKs.
         * Pause and PrintScreen share historical scan identities with other
         * keys, so preserve the normalized physical key's explicit identity. */
        switch (event->data.key.key) {
        case BASE_KEY_CONTROL: vk = VK_CONTROL; break;
        case BASE_KEY_ALT: vk = VK_MENU; break;
        case BASE_KEY_SHIFT: vk = VK_SHIFT; break;
        case BASE_KEY_PAUSE: vk = VK_PAUSE; break;
        case BASE_KEY_BREAK: vk = VK_CANCEL; break;
        case BASE_KEY_PRINT_SCREEN: vk = VK_SNAPSHOT; break;
        default: break;
        }
        if (!vk) { SetLastError(ERROR_INVALID_DATA); return FALSE; }
        key->wVirtualKeyCode = (WORD)vk;
        key->wVirtualScanCode = event->data.key.scan_code;
        key->bKeyDown = event->data.key.pressed != 0;
        /* No synthetic Unicode echo for an already accepted physical key. */
    } else { SetLastError(ERROR_NOT_SUPPORTED); return FALSE; }
    record->EventType = KEY_EVENT;
    return TRUE;
}

BOOL frontend_keyboard_accept_record(frontend_window_keyboard_state *state,
    lib_u64 source_identity,const KEY_EVENT_RECORD *key)
{
    unsigned identity;
    if (!state || !key || !source_identity) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (state->releasing || (state->source_identity &&
        state->source_identity != source_identity)) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    if(!key->wVirtualScanCode && key->wVirtualKeyCode==VK_PACKET) {
        state->source_identity=source_identity;state->locks=key->dwControlKeyState&KEY_LOCK_BITS;
        return TRUE;
    }
    if(!frontend_keyboard_key_identity(key,&identity) || identity>=ARRAYSIZE(state->held)) {
        SetLastError(ERROR_INVALID_DATA);return FALSE;
    }
    state->source_identity=source_identity;state->locks=key->dwControlKeyState&KEY_LOCK_BITS;
    if(key->bKeyDown) {
        if(!state->held[identity].bKeyDown)++state->held_count;
        state->held[identity]=*key;
    } else {
        if(state->held[identity].bKeyDown)--state->held_count;
        ZeroMemory(&state->held[identity],sizeof(state->held[identity]));
    }
    return TRUE;
}

BOOL frontend_window_keyboard_accept(frontend_window_keyboard_state *state,
    const kvm_input_event *event, DWORD control_state, HKL layout, INPUT_RECORD *record)
{
    if (!state || !event || !record || !event->source_identity) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (state->releasing || (state->source_identity &&
        state->source_identity != event->source_identity)) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    if (!frontend_window_keyboard_record(event, event->type == KVM_EVENT_KEY ?
        delivered_modifiers(state, event, control_state) : control_state, layout, record)) return FALSE;
    return frontend_keyboard_accept_record(state,event->source_identity,&record->Event.KeyEvent);
}

void frontend_window_keyboard_release_begin(frontend_window_keyboard_state *state, BOOL retiring)
{
    state->releasing = TRUE;
    state->retiring = state->retiring || retiring;
}

BOOL frontend_window_keyboard_release_next(frontend_window_keyboard_state *state, INPUT_RECORD *record)
{
    unsigned i;
    DWORD modifiers;
    if (!state || !record) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    ZeroMemory(record, sizeof(*record));
    if (state->releasing) {
        for (i = 0; i < ARRAYSIZE(state->held); ++i) if (state->held[i].bKeyDown) {
            record->EventType = KEY_EVENT;
            record->Event.KeyEvent = state->held[i];
            ZeroMemory(&state->held[i], sizeof(state->held[i]));
            --state->held_count;
            modifiers = state->locks;
            if (state->held[0x1d].bKeyDown) modifiers |= LEFT_CTRL_PRESSED;
            if (state->held[0x11d].bKeyDown) modifiers |= RIGHT_CTRL_PRESSED;
            if (state->held[0x38].bKeyDown) modifiers |= LEFT_ALT_PRESSED;
            if (state->held[0x138].bKeyDown) modifiers |= RIGHT_ALT_PRESSED;
            if (state->held[0x2a].bKeyDown || state->held[0x36].bKeyDown) modifiers |= SHIFT_PRESSED;
            if(state->held[512u+VK_LCONTROL].bKeyDown)modifiers|=LEFT_CTRL_PRESSED;
            if(state->held[512u+VK_RCONTROL].bKeyDown)modifiers|=RIGHT_CTRL_PRESSED;
            if(state->held[512u+VK_LMENU].bKeyDown)modifiers|=LEFT_ALT_PRESSED;
            if(state->held[512u+VK_RMENU].bKeyDown)modifiers|=RIGHT_ALT_PRESSED;
            if(state->held[512u+VK_SHIFT].bKeyDown || state->held[512u+VK_LSHIFT].bKeyDown ||
                state->held[512u+VK_RSHIFT].bKeyDown)modifiers|=SHIFT_PRESSED;
            if(state->held[512u+VK_CONTROL].bKeyDown)modifiers|=
                state->held[512u+VK_CONTROL].dwControlKeyState&(LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED);
            if(state->held[512u+VK_MENU].bKeyDown)modifiers|=
                state->held[512u+VK_MENU].dwControlKeyState&(LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED);
            if((i<512u && (i&256u)) || (record->Event.KeyEvent.dwControlKeyState&ENHANCED_KEY))
                modifiers|=ENHANCED_KEY;
            record->Event.KeyEvent.bKeyDown = FALSE;
            record->Event.KeyEvent.wRepeatCount = 1;
            record->Event.KeyEvent.dwControlKeyState = modifiers;
            return TRUE;
        }
        state->releasing = FALSE;
        if (state->retiring) state->source_identity = 0;
        state->retiring = FALSE;
    }
    SetLastError(ERROR_NO_DATA);
    return FALSE;
}
