#include "compat/include/mvdm_softpc_mouse_bridge.h"
#include "compat/include/mvdm_keyboard_history.h"

BOOL ntvdm_console_read_input_tagged(HANDLE,PINPUT_RECORD,uint64_t *,DWORD,LPDWORD,BOOL,const uint64_t *,DWORD);
BOOL ntvdm_console_prepend_keys_tagged(HANDLE,PINPUT_RECORD,const uint64_t *,DWORD,LPDWORD);

static void emit(INPUT_RECORD *r,WORD vk,WORD scan,BOOL down,WORD repeat,WCHAR ch,DWORD flags)
{
    *r=(INPUT_RECORD){.EventType=KEY_EVENT,.Event.KeyEvent={down,repeat,vk,scan,{ch},flags}};
}
static DWORD nt_rdp_normalize_key(const KEY_EVENT_RECORD *k,INPUT_RECORD *out)
{
    HKL layout=GetKeyboardLayout(0);
    WCHAR ch=k->uChar.UnicodeChar;
    DWORD flags=k->dwControlKeyState,mods=LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED|LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED;
    if(k->wVirtualScanCode || !ch || (flags&mods)){
        out->EventType=KEY_EVENT;
        out->Event.KeyEvent=*k;
        if(!k->wVirtualScanCode)out->Event.KeyEvent.wVirtualScanCode=(WORD)MapVirtualKeyExW(k->wVirtualKeyCode,MAPVK_VK_TO_VSC,layout);
        return 1;
    }
    if(!k->bKeyDown)return 0;
    SHORT map=VkKeyScanExW(ch,layout);
    WORD vk=LOBYTE(map),scan=(WORD)MapVirtualKeyExW(vk,MAPVK_VK_TO_VSC,layout);
    DWORD n=0;
    if(map!=-1 && scan && !(HIBYTE(map)&~1)){
        flags&=~SHIFT_PRESSED;
        if(map&256){flags|=SHIFT_PRESSED;emit(out+n++,VK_SHIFT,0x2a,TRUE,1,0,flags);}
        emit(out+n++,vk,scan,TRUE,max(k->wRepeatCount,1),ch,flags);
        emit(out+n++,vk,scan,FALSE,1,ch,flags);
        if(map&256)emit(out+n++,VK_SHIFT,0x2a,FALSE,1,0,flags&~SHIFT_PRESSED);
    }else{
        BYTE value;
        BOOL replaced;
        if(WideCharToMultiByte(CP_OEMCP,WC_NO_BEST_FIT_CHARS,&ch,1,(char*)&value,1,NULL,&replaced)!=1 || replaced)return 0;
        static const WORD keypad[]={0x52,0x4f,0x50,0x51,0x4b,0x4c,0x4d,0x47,0x48,0x49};
        emit(out+n++,VK_MENU,0x38,TRUE,1,0,LEFT_ALT_PRESSED);
        for(unsigned d=value>=100?100:value>=10?10:1;d;d/=10){
            WORD i=(value/d)%10;
            emit(out+n++,VK_NUMPAD0+i,keypad[i],TRUE,1,0,LEFT_ALT_PRESSED);
            emit(out+n++,VK_NUMPAD0+i,keypad[i],FALSE,1,0,LEFT_ALT_PRESSED);
        }
        emit(out+n++,VK_MENU,0x38,FALSE,1,0,0);
    }
    return n;
}
BOOL ntvdm_console_read_pc_input(HANDLE h,PINPUT_RECORD out,DWORD capacity,PDWORD got,DWORD flags)
{
    if(!got || !out || capacity<NTVDM_PC_INPUT_RECORDS || flags!=CONSOLE_READ_NOWAIT){
        SetLastError(ERROR_INVALID_PARAMETER);return FALSE;
    }
    *got=0;
    DWORD room=mvdm_softpc_mouse_capacity(mvdm_softpc_mouse_current()),n;
    if(!room)return TRUE;
    INPUT_RECORD raw[5];
    uint64_t tags[5],live[MVDM_KEY_HISTORY_CAPACITY],keys[NTVDM_PC_INPUT_RECORDS]={0};
    if(!ntvdm_console_read_input_tagged(h,raw,NULL,min(room,5),&n,TRUE,NULL,0))return FALSE;
    if(!n)return TRUE;
    DWORD nlive=mvdm_keyboard_history_live(&nt_keyboard_history,live);
    if(!ntvdm_console_read_input_tagged(h,raw,tags,n,&n,FALSE,live,nlive))return FALSE;
    unsigned total=0;
    for(DWORD i=0;i<n;i++){
        if(raw[i].EventType==KEY_EVENT){
            DWORD added=nt_rdp_normalize_key(&raw[i].Event.KeyEvent,out+*got);
            if(added==1)keys[total]=tags[i];
            total+=added; *got+=added;
        }else out[(*got)++]=raw[i];
    }
    return mvdm_keyboard_history_record_batch(&nt_keyboard_history,keys,total);
}
BOOL WINAPI WriteConsoleInputVDMW(HANDLE h,PINPUT_RECORD input,DWORD n,LPDWORD written)
{
    uint64_t tags[MVDM_KEY_HISTORY_CAPACITY];
    BOOL tagged=FALSE;
    if(!written || n>_countof(tags)){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    for(DWORD i=0;i<n;i++){
        tags[i]=mvdm_keyboard_history_receipt(&nt_keyboard_history,n-i);
        if(tags[i])tagged=TRUE;
    }
    return ntvdm_console_prepend_keys_tagged(h,input,tagged?tags:NULL,n,written);
}
