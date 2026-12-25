#include "compat/include/mvdm_keyboard_history.h"
#include "compat/include/mvdm_softpc_mouse_bridge.h"

static INPUT_RECORD compat_console_stroke(WORD key,WORD scan,DWORD control,BOOL down){
    return (INPUT_RECORD){.EventType=KEY_EVENT,.Event.KeyEvent={down,1,key,scan,{0},control}};
}
static DWORD compat_console_nt_rdp_normalize_key(const KEY_EVENT_RECORD *src,INPUT_RECORD *dst){
    HKL layout=GetKeyboardLayout(0);
    DWORD flags=src->dwControlKeyState;
    WCHAR ch=src->uChar.UnicodeChar;
    if(src->wVirtualScanCode || !ch || (flags&15)){
        dst->EventType=KEY_EVENT;dst->Event.KeyEvent=*src;
        if(!src->wVirtualScanCode)dst->Event.KeyEvent.wVirtualScanCode=(WORD)MapVirtualKeyExW(src->wVirtualKeyCode,MAPVK_VK_TO_VSC,layout);
        return 1;
    }
    if(!src->bKeyDown)return 0;
    WORD code=(WORD)VkKeyScanExW(ch,layout),key=LOBYTE(code);
    WORD scan=(WORD)MapVirtualKeyExW(key,MAPVK_VK_TO_VSC,layout);
    INPUT_RECORD *it=dst;
    if(code<512 && scan){
        DWORD normal=flags&~SHIFT_PRESSED,shift=HIBYTE(code)?SHIFT_PRESSED:0;
        if(shift)*it++=compat_console_stroke(VK_SHIFT,42,normal|shift,TRUE);
        *it=compat_console_stroke(key,scan,normal|shift,TRUE);
        it->Event.KeyEvent.uChar.UnicodeChar=ch;
        it[1]=*it;it[1].Event.KeyEvent.bKeyDown=FALSE;
        it->Event.KeyEvent.wRepeatCount=max(1,src->wRepeatCount);it+=2;
        if(shift)*it++=compat_console_stroke(VK_SHIFT,42,normal,FALSE);
    }else{
        BYTE value;BOOL used;
        if(!WideCharToMultiByte(CP_OEMCP,WC_NO_BEST_FIT_CHARS,&ch,1,(char *)&value,1,NULL,&used) || used)return 0;
        *it++=compat_console_stroke(VK_MENU,56,LEFT_ALT_PRESSED,TRUE);
        unsigned divisor=1;
        while(divisor*10<=value)divisor*=10;
        for(;divisor;divisor/=10){
            static const BYTE keypad[]={82,79,80,81,75,76,77,71,72,73};
            unsigned digit=value/divisor%10;
            *it++=compat_console_stroke((WORD)(VK_NUMPAD0+digit),keypad[digit],LEFT_ALT_PRESSED,TRUE);
            *it++=compat_console_stroke((WORD)(VK_NUMPAD0+digit),keypad[digit],LEFT_ALT_PRESSED,FALSE);
        }
        *it++=compat_console_stroke(VK_MENU,56,0,FALSE);
    }
    return (DWORD)(it-dst);
}
BOOL ntvdm_console_read_pc_input(HANDLE handle,PINPUT_RECORD dst,DWORD limit,PDWORD count,DWORD options){
    if(!count || !dst || limit<NTVDM_PC_INPUT_RECORDS || options!=CONSOLE_READ_NOWAIT){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    *count=0;
    DWORD space=compat_console_softpc_mouse_capacity(mvdm_softpc_mouse_current()),received;
    if(!space)return TRUE;
    INPUT_RECORD events[5];
    unsigned keys=0;
    if(!compat_console_read_input(handle,events,min(5,space),&received))return FALSE;
    for(DWORD i=0;i<received;i++){
        if(events[i].EventType!=KEY_EVENT){dst[(*count)++]=events[i];continue;}
        DWORD span=compat_console_nt_rdp_normalize_key(&events[i].Event.KeyEvent,dst+*count);
        keys+=span;*count+=span;
    }
    return compat_console_keyboard_history_record_batch(&nt_keyboard_history,keys);
}
