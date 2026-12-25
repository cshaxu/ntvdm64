#include "input_fixture.h"
#include "lib/base/input_adapter_interface.h"
#include "kvm/base/hotkey_interface.h"

static lib_key_event ntcon_exe_test_transition(WORD scan, WORD vk, BOOL extended)
{
    lib_base_keyboard_decoder decoder={0};
    lib_base_keyboard_record native={LIB_BASE_KEYBOARD_TRANSITION,scan,vk,0,
        extended?LIB_KEY_FLAG_EXTENDED:0,0,TRUE,1};
    lib_key_event event;
    assert(lib_base_keyboard_decode(&decoder,&native,&event)==LIB_BASE_KEYBOARD_EMITTED);
    return event;
}

static DWORD ntcon_exe_test_keys(ntcon_exe_frontend_session *s,INPUT_RECORD *out)
{
    compat_console_io_input items[16];
    DWORD count=ntcon_exe_test_receive_records(s,items,ARRAYSIZE(items));
    for(DWORD i=0;i<count;i++)
        assert(items[i].type==KEY_EVENT && compat_console_ntcon_worker_decode_input(items+i,out+i));
    return count;
}
static void ntcon_exe_test_translate(ntcon_exe_frontend_session *s,kvm_types_input_event *e,DWORD mods,HKL layout,
                      INPUT_RECORD *records,DWORD *count)
{
    e->data.key.modifiers=(mods&SHIFT_PRESSED?LIB_KEY_MODIFIER_SHIFT:0) |
        (mods&(LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED)?LIB_KEY_MODIFIER_CONTROL:0) |
        (mods&(LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED)?LIB_KEY_MODIFIER_ALT:0);
    assert(!ntcon_exe_input_event(s,e,TRUE,layout,mods));
    *count=ntcon_exe_test_keys(s,records);
}
static void ntcon_exe_test_returned_dos_tests(BOOL cooked)
{
    ntcon_exe_frontend_session s={0};
    ntcon_exe_test_open_input(&s);
    kvm_types_input_event e={.type=KVM_TYPES_EVENT_KEY,.origin.identity=51};
    INPUT_RECORD records[16];
    const WORD scans[]={0x1e,0x30,0x1c};
    const WORD vks[]={'A','B',VK_RETURN};
    const WCHAR characters[]={L'a',L'b',L'\r'};
    HKL layout=LoadKeyboardLayoutW(L"00000409",0);
    assert(layout);
    for(unsigned i=0;i<ARRAYSIZE(scans);i++){
        /* A complete keystroke arrives between two text readers. */
        if(i==1)ntcon_exe_input_finish(&s);
        if(i==2)assert(!ntcon_exe_input_begin(&s));
        e.data.key=ntcon_exe_test_transition(scans[i],vks[i],FALSE);
        assert(!ntcon_exe_input_event(&s,&e,TRUE,layout,0));
        e.data.key.pressed=0;
        assert(!ntcon_exe_input_event(&s,&e,TRUE,layout,0));
    }
    DWORD count=ntcon_exe_test_keys(&s,records);
    assert(count==6);
    for(unsigned i=0;i<3;i++){
        assert(records[2*i].Event.KeyEvent.wVirtualScanCode==scans[i]);
        assert(records[2*i].Event.KeyEvent.uChar.UnicodeChar==characters[i]);
        assert(!records[2*i+1].Event.KeyEvent.bKeyDown);
    }
    if(cooked) {
        HANDLE console=CreateFileW(L"CONIN$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        DWORD mode=0,written,read;WCHAR text[16];
        assert(console!=INVALID_HANDLE_VALUE && GetConsoleMode(console,&mode));
        assert(SetConsoleMode(console,ENABLE_LINE_INPUT|ENABLE_PROCESSED_INPUT));
        assert(FlushConsoleInputBuffer(console));
        assert(WriteConsoleInputW(console,records,count,&written) && written==count);
        assert(ReadConsoleW(console,text,ARRAYSIZE(text),&read,NULL));
        assert(read==4 && !memcmp(text,L"ab\r\n",4*sizeof(WCHAR)));
        assert(SetConsoleMode(console,mode));CloseHandle(console);
    }

    ntcon_exe_test_close_input(&s);
    puts("PASS DOS-dispatched records retain one physical make/break and native cooked typeahead characters");
}

static void ntcon_exe_test_native_tests(BOOL cooked)
{
    ntcon_exe_frontend_session state={0};ntcon_exe_test_open_input(&state);
    kvm_types_input_event event={0};INPUT_RECORD records[16],line[4];
    DWORD count;HKL layout=LoadKeyboardLayoutW(L"00000409",0);
    assert(layout);
    event.type=KVM_TYPES_EVENT_KEY;event.origin.identity=1;event.data.key=ntcon_exe_test_transition(0x1e,'A',FALSE);
    ntcon_exe_test_translate(&state,&event,0,layout,records,&count);
    assert(count==1 && records[0].Event.KeyEvent.uChar.UnicodeChar==L'a');line[0]=records[0];
    assert(event.data.key.scan_code==0x1e && !event.data.key.utf16);
    event.data.key=ntcon_exe_test_transition(0x30,'B',FALSE);
    ntcon_exe_test_translate(&state,&event,SHIFT_PRESSED,layout,records,&count);
    assert(count==1 && records[0].Event.KeyEvent.uChar.UnicodeChar==L'B');line[1]=records[0];
    event.data.key=ntcon_exe_test_transition(0x1c,VK_RETURN,FALSE);
    ntcon_exe_test_translate(&state,&event,0,layout,records,&count);
    assert(count==1 && records[0].Event.KeyEvent.uChar.UnicodeChar==L'\r');line[2]=records[0];
    event.data.key.pressed=FALSE;
    ntcon_exe_test_translate(&state,&event,0,layout,records,&count);
    assert(count==1 && !records[0].Event.KeyEvent.bKeyDown && !records[0].Event.KeyEvent.uChar.UnicodeChar);
    event=(kvm_types_input_event){.type=KVM_TYPES_EVENT_KEY};event.data.key.scalar=0x1f600;
    ntcon_exe_test_translate(&state,&event,0,layout,records,&count);
    assert(count==2 && records[0].Event.KeyEvent.uChar.UnicodeChar==0xd83d && records[1].Event.KeyEvent.uChar.UnicodeChar==0xde00);
    assert(!ntcon_exe_input_layout(&state.input,NULL));
    {
        HKL international=LoadKeyboardLayoutW(L"00020409",0);
        assert(international);
        event.data.key=ntcon_exe_test_transition(0x28,VK_OEM_7,FALSE);
        ntcon_exe_test_translate(&state,&event,0,international,records,&count);
        assert(count==1 && !records[0].Event.KeyEvent.uChar.UnicodeChar);
        event.data.key=ntcon_exe_test_transition(0x12,'E',FALSE);
        ntcon_exe_test_translate(&state,&event,0,international,records,&count);
        assert(count==1 && records[0].Event.KeyEvent.uChar.UnicodeChar==0xe9);
        event.data.key=ntcon_exe_test_transition(0x28,VK_OEM_7,FALSE);
        ntcon_exe_test_translate(&state,&event,0,international,records,&count);
        assert(!ntcon_exe_input_layout(&state.input,NULL));
        event.data.key=ntcon_exe_test_transition(0x12,'E',FALSE);
        ntcon_exe_test_translate(&state,&event,0,international,records,&count);
        assert(count==1 && records[0].Event.KeyEvent.uChar.UnicodeChar==L'e');
        assert(!ntcon_exe_input_layout(&state.input,NULL));
        event.data.key=ntcon_exe_test_transition(0x28,VK_OEM_7,FALSE);
        ntcon_exe_test_translate(&state,&event,0,international,records,&count);
        event.data.key=ntcon_exe_test_transition(0x30,'B',FALSE);
        ntcon_exe_test_translate(&state,&event,0,international,records,&count);
        assert(count==2 && records[0].Event.KeyEvent.uChar.UnicodeChar==L'\'' &&
            records[0].Event.KeyEvent.wVirtualScanCode==0 &&
            records[0].Event.KeyEvent.wVirtualKeyCode==VK_PACKET);
        assert(records[1].Event.KeyEvent.uChar.UnicodeChar==L'b' &&
            records[1].Event.KeyEvent.wVirtualScanCode==0x30);
        assert(!ntcon_exe_input_layout(&state.input,NULL));
        puts("PASS noncomposing dead key retains character-only prefix and one physical trailing key");
        puts("PASS Windows dead-key composition and retirement discard without injecting a space");
    }
    if(cooked) {
        HANDLE input=CreateFileW(L"CONIN$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        DWORD mode=0,read;WCHAR text[16];
        assert(input!=INVALID_HANDLE_VALUE && GetConsoleMode(input,&mode));
        assert(SetConsoleMode(input,ENABLE_LINE_INPUT|ENABLE_PROCESSED_INPUT));
        assert(FlushConsoleInputBuffer(input));
        assert(WriteConsoleInputW(input,line,3,&count) && count==3);
        assert(ReadConsoleW(input,text,16,&read,NULL));
        assert(read==4 && !memcmp(text,L"aB\r\n",4*sizeof(WCHAR)));
        {
            INPUT_RECORD returned[6];DWORD index;
            /* Original ReturnUnusedKeyEvents can hand the very same records
             * to a native Console. Scans are sufficient for the DOS keyboard,
             * but WriteConsoleInput does not translate them into characters.
             * A converted sentinel bounds this negative test without a hang. */
            memcpy(returned,line,3*sizeof(*line));
            for(index=0;index<3;++index)returned[index].Event.KeyEvent.uChar.UnicodeChar=0;
            memcpy(returned+3,line,3*sizeof(*line));
            assert(WriteConsoleInputW(input,returned,6,&count) && count==6);
            assert(ReadConsoleW(input,text,16,&read,NULL));
            assert(read==4 && !memcmp(text,L"aB\r\n",4*sizeof(WCHAR)));
            puts("PASS negative native contract: returned scan-only aB/Enter produces no cooked text; converted sentinel completes");
        }
        assert(SetConsoleMode(input,mode));CloseHandle(input);
        puts("PASS real Windows cooked ReadConsole consumes converted aB and Enter exactly once");
    }
    ntcon_exe_test_close_input(&state);
    puts("PASS native layout characters, key-up, supplementary Unicode; DOS records unchanged");
}

/* INPUT_RECORD has padding between the discriminator and the union. */
static void ntcon_exe_test_same_key(const INPUT_RECORD *a,const INPUT_RECORD *b)
{
    assert(a->EventType==KEY_EVENT && b->EventType==KEY_EVENT);
    assert(!memcmp(&a->Event.KeyEvent,&b->Event.KeyEvent,sizeof(KEY_EVENT_RECORD)));
}

typedef struct {
    ntcon_exe_frontend_session *s;
    BOOL window;
} ntcon_exe_test_route;
static lib_bool ntcon_exe_test_route_key(void *ctx,const kvm_types_input_event *e)
{
    ntcon_exe_test_route *r=ctx;
    if(e->type==KVM_TYPES_EVENT_HOTKEY)r->window=TRUE;
    else assert(!ntcon_exe_input_event(r->s,e,FALSE,NULL,0));
    return LIB_TRUE;
}
static void ntcon_exe_test_submit(kvm_base_hotkey_matcher *matcher,lib_base_keyboard_decoder *decoder,ntcon_exe_test_route *target,INPUT_RECORD *record)
{
    KEY_EVENT_RECORD *k=&record->Event.KeyEvent;
    lib_key_record raw={k->dwControlKeyState,k->wVirtualKeyCode,k->wVirtualScanCode,
        k->uChar.UnicodeChar,k->wRepeatCount,!!k->bKeyDown};
    kvm_types_input_event event={.type=KVM_TYPES_EVENT_KEY};
    lib_base_keyboard_decode_console(decoder,&raw,&event.data.key);
    assert(kvm_base_hotkey_matcher_submit(matcher,&event,ntcon_exe_test_route_key,target,LIB_TRUE));
}
static void ntcon_exe_test_console_shortcut_tests(void)
{
    const DWORD ctrl = LEFT_CTRL_PRESSED, alt = LEFT_ALT_PRESSED;
    ntcon_exe_frontend_session s={0};ntcon_exe_test_open_input(&s);
    INPUT_RECORD output[16], events[] = {
        {KEY_EVENT, {.KeyEvent={TRUE,1,VK_CONTROL,0x1d,{0},ctrl}}},
        {KEY_EVENT, {.KeyEvent={TRUE,1,VK_MENU,0x38,{0},ctrl|alt}}},
        {KEY_EVENT, {.KeyEvent={TRUE,3,'I',0x17,{0},ctrl|alt}}},
        {KEY_EVENT, {.KeyEvent={FALSE,1,'I',0x17,{0},ctrl|alt}}},
        {KEY_EVENT, {.KeyEvent={FALSE,1,VK_MENU,0x38,{0},ctrl}}},
        {KEY_EVENT, {.KeyEvent={FALSE,1,VK_CONTROL,0x1d,{0},0}}}
    };
    kvm_base_hotkey_matcher matcher;
    lib_base_keyboard_decoder decoder={0};
    ntcon_exe_test_route batch={&s};
    kvm_base_hotkey_registry registry={{{'I',LIB_KEY_MODIFIER_CONTROL|LIB_KEY_MODIFIER_ALT,KVM_TYPES_TOGGLE_INTERFACE,LIB_TRUE}},1};
    unsigned i;
    kvm_base_hotkey_matcher_initialize(&matcher,&registry);
    for (i=0; i<2; ++i) ntcon_exe_test_submit(&matcher,&decoder,&batch,&events[i]);
    assert(!s.input.count && !batch.window);
    /* Next read, including an auto-repeat. No make or break escapes. */
    batch.window=FALSE;
    ntcon_exe_test_submit(&matcher,&decoder,&batch,&events[2]);
    assert(!batch.window && !s.input.count);
    for (i=2; i<ARRAYSIZE(events); ++i) ntcon_exe_test_submit(&matcher,&decoder,&batch,&events[i]);
    assert(batch.window && !s.input.count && !matcher.held_count);

    /* An ordinary Ctrl+Alt chord must retain its native text and repeat count. */
    events[2].Event.KeyEvent.wVirtualKeyCode=events[3].Event.KeyEvent.wVirtualKeyCode='X';
    events[2].Event.KeyEvent.wVirtualScanCode=events[3].Event.KeyEvent.wVirtualScanCode=0x2d;
    events[2].Event.KeyEvent.uChar.UnicodeChar=0x20ac;
    batch.window=FALSE;
    for (i=0; i<ARRAYSIZE(events); ++i) ntcon_exe_test_submit(&matcher,&decoder,&batch,&events[i]);
    assert(!batch.window && ntcon_exe_test_keys(&s,output)==ARRAYSIZE(events));
    for(i=0;i<ARRAYSIZE(events);i++)ntcon_exe_test_same_key(events+i,output+i);

    /* A held prefix can span reads. Each replay keeps its own native fields. */

    INPUT_RECORD repeat=events[0];
    repeat.Event.KeyEvent.wRepeatCount=5;
    repeat.Event.KeyEvent.dwControlKeyState|=NUMLOCK_ON;
    ntcon_exe_test_submit(&matcher,&decoder,&batch,&events[0]);
    ntcon_exe_test_submit(&matcher,&decoder,&batch,&repeat);assert(!s.input.count);
    ntcon_exe_test_submit(&matcher,&decoder,&batch,&events[5]);assert(ntcon_exe_test_keys(&s,output)==3);
    ntcon_exe_test_same_key(output,events);
    ntcon_exe_test_same_key(output+1,&repeat);
    ntcon_exe_test_same_key(output+2,&events[5]);

    /* Alt alone still opens a guest menu. Source loss cancels a pending make. */
    events[1].Event.KeyEvent.dwControlKeyState=RIGHT_ALT_PRESSED|ENHANCED_KEY;
    events[4].Event.KeyEvent.dwControlKeyState=ENHANCED_KEY;
    batch.window=FALSE;
    ntcon_exe_test_submit(&matcher,&decoder,&batch,&events[0]);
    kvm_base_hotkey_matcher_discard(&matcher);
    ntcon_exe_test_submit(&matcher,&decoder,&batch,&events[1]);assert(!s.input.count);
    ntcon_exe_test_submit(&matcher,&decoder,&batch,&events[4]);assert(ntcon_exe_test_keys(&s,output)==2);
    ntcon_exe_test_same_key(output,&events[1]);
    ntcon_exe_test_same_key(output+1,&events[4]);
    kvm_base_hotkey_matcher_discard(&matcher);
    ntcon_exe_test_close_input(&s);
}

static void ntcon_exe_test_owner_transitions(void)
{
    ntcon_exe_frontend_session s={0};
    ntcon_exe_test_open_input(&s);
    HKL layout=GetKeyboardLayout(0);
    INPUT_RECORD out[16];
    kvm_types_input_event e={.type=KVM_TYPES_EVENT_KEY};
    /* Only the first make reaches the retiring reader. The second must
       remain paired even when released before the next read. */
    e.data.key=ntcon_exe_test_transition(0x36,VK_RSHIFT,FALSE);
    e.data.key.modifiers=LIB_KEY_MODIFIER_SHIFT;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,layout,SHIFT_PRESSED) && ntcon_exe_test_keys(&s,out)==1);
    e.data.key=ntcon_exe_test_transition(0x1d,VK_RCONTROL,TRUE);
    e.data.key.modifiers=LIB_KEY_MODIFIER_SHIFT|LIB_KEY_MODIFIER_CONTROL;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,layout,SHIFT_PRESSED|RIGHT_CTRL_PRESSED));
    ntcon_exe_input_finish(&s);
    assert(!ntcon_exe_input_begin(&s));
    e.data.key.pressed=0;
    e.data.key.modifiers=LIB_KEY_MODIFIER_SHIFT;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,layout,SHIFT_PRESSED));
    e.data.key=ntcon_exe_test_transition(0x36,VK_RSHIFT,FALSE);
    e.data.key.pressed=0;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,layout,0));
    assert(ntcon_exe_test_keys(&s,out)==2);
    for(int i=0;i<2;i++) {
        const KEY_EVENT_RECORD *k=&out[i].Event.KeyEvent;
        assert(k->bKeyDown==!i && k->wVirtualKeyCode==VK_CONTROL && k->wVirtualScanCode==0x1d);
        assert(k->dwControlKeyState&ENHANCED_KEY);
    }
    assert(!ntcon_exe_input_reset(&s) && !ntcon_exe_test_keys(&s,out));
    /* Returning an unused make transfers it even if the physical key is
       released while the graphics reader is still detached. */
    e.data.key=ntcon_exe_test_transition(0x37,VK_SNAPSHOT,TRUE);
    compat_console_io_input make;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,layout,0) && ntcon_exe_test_receive_records(&s,&make,1)==1);
    compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_PREPEND_KEYS,.state.count=1,.data=(BYTE *)&make};
    compat_console_io_reply r={0};
    assert(!ntcon_exe_input_op(&s,&q,&r) && r.state.count==1);
    ntcon_exe_input_finish(&s);
    s.frame=&(kvm_types_window_frame){.graphics=&(kvm_types_window_graphics_frame){0}};
    e.data.key.pressed=0;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,layout,0));
    s.frame=NULL;
    assert(!ntcon_exe_input_begin(&s) && ntcon_exe_test_keys(&s,out)==2);
    assert(out->Event.KeyEvent.bKeyDown && !out[1].Event.KeyEvent.bKeyDown &&
        out[1].Event.KeyEvent.wVirtualKeyCode==VK_SNAPSHOT);
    assert(!ntcon_exe_input_reset(&s) && !ntcon_exe_test_keys(&s,out));
    ntcon_exe_test_close_input(&s);
}

static void ntcon_exe_test_transitions(void)
{
    ntcon_exe_frontend_session s={0};
    ntcon_exe_test_open_input(&s);
    INPUT_RECORD out[16];
    HKL layout=GetKeyboardLayout(0);
    ntcon_exe_message m={.layout=layout,.event={.type=KVM_TYPES_EVENT_KEY,.origin={37,KVM_TYPES_INPUT_WINDOW}}};
    lib_key_event *key=&m.event.data.key;
    s.window=TRUE;s.source[1]=37;
    *key=ntcon_exe_test_transition(0x1e,'A',FALSE);
    HANDLE ready=s.input_ready;s.input_ready=NULL;
    assert(ntcon_exe_handle(&s,&m)==ERROR_INVALID_HANDLE && !s.input.count);
    s.input_ready=ready;
    assert(!ntcon_exe_handle(&s,&m) && ntcon_exe_test_keys(&s,out)==1 && out->Event.KeyEvent.bKeyDown);
    m.event.type=KVM_TYPES_EVENT_INPUT_RESET;
    m.event.origin.identity=38;
    assert(!ntcon_exe_handle(&s,&m) && !s.input.count);
    m.event.origin.identity=37;
    s.input_ready=NULL;
    assert(ntcon_exe_handle(&s,&m)==ERROR_INVALID_HANDLE && !s.input.count);
    s.input_ready=ready;
    assert(!ntcon_exe_handle(&s,&m) && ntcon_exe_test_keys(&s,out)==1 && !out->Event.KeyEvent.bKeyDown);
    assert(!ntcon_exe_handle(&s,&m) && !ntcon_exe_test_keys(&s,out));
    puts("PASS failed sink does not commit press/release; reset sends one matching break");
    m.event.type=KVM_TYPES_EVENT_KEY;
    /* Delayed KVM delivery can outlive the native chord. No side from GetKeyboardState. */
    const struct { WORD scan,vk; BYTE modifier; DWORD side; } edges[]={
        {29,VK_CONTROL,LIB_KEY_MODIFIER_CONTROL,LEFT_CTRL_PRESSED},
        {29,VK_CONTROL,LIB_KEY_MODIFIER_CONTROL,RIGHT_CTRL_PRESSED},
        {56,VK_MENU,LIB_KEY_MODIFIER_ALT,LEFT_ALT_PRESSED},
        {56,VK_MENU,LIB_KEY_MODIFIER_ALT,RIGHT_ALT_PRESSED},
        {42,VK_SHIFT,LIB_KEY_MODIFIER_SHIFT,SHIFT_PRESSED},
        {54,VK_SHIFT,LIB_KEY_MODIFIER_SHIFT,SHIFT_PRESSED}
    };
    for(unsigned i=0;i<ARRAYSIZE(edges);++i){
        DWORD side=edges[i].side;
        BOOL ext=side==RIGHT_CTRL_PRESSED || side==RIGHT_ALT_PRESSED;
        *key=ntcon_exe_test_transition(edges[i].scan,edges[i].vk,ext);
        key->modifiers=edges[i].modifier;
        assert(!ntcon_exe_handle(&s,&m));
        *key=ntcon_exe_test_transition(0x1e,'A',FALSE);
        key->modifiers=edges[i].modifier;
        assert(!ntcon_exe_handle(&s,&m) && ntcon_exe_test_keys(&s,out)==2);
        assert(out[0].Event.KeyEvent.wVirtualScanCode==edges[i].scan);
        assert(out[0].Event.KeyEvent.dwControlKeyState==(side|(ext?ENHANCED_KEY:0)));
        assert(out[1].Event.KeyEvent.dwControlKeyState==side);
        assert(!ntcon_exe_input_reset(&s) && ntcon_exe_test_keys(&s,out)==2);
    }
    puts("PASS KVM physical left/right Ctrl, Alt and Shift without native side hints");
    *key=ntcon_exe_test_transition(0x1d,VK_RCONTROL,TRUE);
    key->modifiers=LIB_KEY_MODIFIER_CONTROL;
    m.controls=RIGHT_CTRL_PRESSED|NUMLOCK_ON;
    assert(!ntcon_exe_handle(&s,&m) && !ntcon_exe_handle(&s,&m));
    assert(ntcon_exe_test_keys(&s,out)==2 && out->Event.KeyEvent.wVirtualKeyCode==VK_CONTROL);
    assert(out->Event.KeyEvent.dwControlKeyState==(ENHANCED_KEY|m.controls));
    *key=ntcon_exe_test_transition(0x1e,'A',FALSE);
    key->modifiers=LIB_KEY_MODIFIER_CONTROL;
    assert(!ntcon_exe_handle(&s,&m) && ntcon_exe_test_keys(&s,out)==1);
    assert(!ntcon_exe_input_reset(&s) && ntcon_exe_test_keys(&s,out)==2);
    assert(!out->Event.KeyEvent.bKeyDown && out->Event.KeyEvent.wVirtualScanCode==0x1e);
    assert(out->Event.KeyEvent.dwControlKeyState==m.controls);
    assert(!out[1].Event.KeyEvent.bKeyDown && out[1].Event.KeyEvent.dwControlKeyState==(NUMLOCK_ON|ENHANCED_KEY));
    assert(!ntcon_exe_input_reset(&s) && !ntcon_exe_test_keys(&s,out));
    puts("PASS input reset: source isolation, rejected sink, idempotence and live-source reuse");
    compat_console_io_input record={.type=KEY_EVENT,.event.key={1,3,VK_RCONTROL,0,0,RIGHT_CTRL_PRESSED}};
    assert(!ntcon_exe_input_emit(&s,record) && !ntcon_exe_input_emit(&s,record));
    record.event.key.virtual_key=VK_PACKET;record.event.key.character='a';
    assert(!ntcon_exe_input_emit(&s,record));
    assert(ntcon_exe_test_keys(&s,out)==3 && !ntcon_exe_input_reset(&s) && ntcon_exe_test_keys(&s,out)==1);
    assert(!out->Event.KeyEvent.bKeyDown && out->Event.KeyEvent.wRepeatCount==1 &&
        out->Event.KeyEvent.wVirtualKeyCode==VK_RCONTROL && !(out->Event.KeyEvent.dwControlKeyState&ENHANCED_KEY));
    record=(compat_console_io_input){.type=KEY_EVENT,.event.key={1,1,VK_CONTROL,0xe01d,0,RIGHT_CTRL_PRESSED}};
    assert(!ntcon_exe_input_emit(&s,record) && ntcon_exe_test_keys(&s,out)==1);
    assert(!ntcon_exe_input_reset(&s) && ntcon_exe_test_keys(&s,out)==1 && (out->Event.KeyEvent.dwControlKeyState&ENHANCED_KEY));
    /* A short read must keep the reset live through the scanless-key range. */
    compat_console_io_input first,letter={.type=KEY_EVENT,.event.key={1,2,'X',0,L'x'}};
    assert(!ntcon_exe_input_emit(&s,record) && !ntcon_exe_input_emit(&s,letter) && ntcon_exe_test_keys(&s,out)==2 && !ntcon_exe_input_reset(&s));
    assert(ntcon_exe_test_receive_records(&s,&first,1)==1 && first.event.key.scan==0xe01d && !first.event.key.key_down);
    assert(WaitForSingleObject(ready,0)==WAIT_OBJECT_0 && ntcon_exe_test_keys(&s,out)==1);
    assert(!out->Event.KeyEvent.bKeyDown && out->Event.KeyEvent.uChar.UnicodeChar==L'x');
    const struct {WORD scan,vk;lib_key code;DWORD controls;BOOL extended;} cases[]={
        {0x1e,'A','A',SHIFT_PRESSED|CAPSLOCK_ON,FALSE},
        {0x38,VK_MENU,LIB_KEY_ALT,RIGHT_ALT_PRESSED|LEFT_CTRL_PRESSED,TRUE},
        {0x46,VK_CANCEL,LIB_KEY_BREAK,LEFT_CTRL_PRESSED,TRUE},
        {0x37,VK_SNAPSHOT,LIB_KEY_PRINT_SCREEN,0,TRUE},
        {0x45,VK_PAUSE,LIB_KEY_PAUSE,0,FALSE},
        {0x2a,VK_SHIFT,LIB_KEY_SHIFT,SHIFT_PRESSED,FALSE},
        {0x4f,VK_NUMPAD1,LIB_KEY_KEYPAD_1,NUMLOCK_ON,FALSE},
        {0x4f,VK_END,LIB_KEY_END,0,FALSE},
        {0x4f,VK_END,LIB_KEY_END,0,TRUE}
    };
    for(unsigned i=0;i<ARRAYSIZE(cases);i++){
        *key=ntcon_exe_test_transition(cases[i].scan,cases[i].vk,cases[i].extended);
        assert(key->key==cases[i].code);
        DWORD n;
        ntcon_exe_test_translate(&s,&m.event,cases[i].controls,layout,out,&n);
        assert(n==1 && out->Event.KeyEvent.bKeyDown && out->Event.KeyEvent.wVirtualKeyCode==cases[i].vk);
        assert(out->Event.KeyEvent.wVirtualScanCode==cases[i].scan);
        assert(out->Event.KeyEvent.dwControlKeyState==(cases[i].controls|(cases[i].extended?ENHANCED_KEY:0)));
        key->pressed=0;
        ntcon_exe_test_translate(&s,&m.event,0,layout,out,&n);
        assert(n==1 && !out->Event.KeyEvent.bKeyDown && out->Event.KeyEvent.wRepeatCount==1);
        assert(!ntcon_exe_input_reset(&s) && !ntcon_exe_test_keys(&s,out));
    }
    *key=(lib_key_event){.scalar=0xe9};
    assert(!ntcon_exe_handle(&s,&m) && ntcon_exe_test_keys(&s,out)==1 && out->Event.KeyEvent.wVirtualKeyCode==VK_PACKET &&
        !out->Event.KeyEvent.wVirtualScanCode && out->Event.KeyEvent.uChar.UnicodeChar==0xe9);
    key->scalar=0x1f600;
    assert(!ntcon_exe_handle(&s,&m) && ntcon_exe_test_keys(&s,out)==2 && out[0].Event.KeyEvent.uChar.UnicodeChar==0xd83d &&
        out[1].Event.KeyEvent.uChar.UnicodeChar==0xde00);
    m.event.origin.identity=38;
    assert(!ntcon_exe_handle(&s,&m) && !s.input.count);
    m.event.origin.identity=37;key->scalar=0xd800;
    assert(ntcon_exe_handle(&s,&m)==ERROR_NO_UNICODE_TRANSLATION && !s.input.count);
    puts("PASS unified text dispatch: surrogate pair, stale source and invalid scalar rejection");
    ntcon_exe_test_close_input(&s);
}
int main(int argc,char **argv)
{
    if(argc==2){
        BOOL cooked=!strcmp(argv[1],"--cooked");
        if(!cooked && strcmp(argv[1],"--host-layout"))return 2;
        ntcon_exe_test_native_tests(cooked);
        ntcon_exe_test_returned_dos_tests(cooked);
        return 0;
    }
    if(argc!=1)return 2;
    ntcon_exe_test_console_shortcut_tests();
    ntcon_exe_test_transitions();
    ntcon_exe_test_owner_transitions();
    return 0;
}
