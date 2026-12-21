#include <conapi.h>
#include <conroute.h>
#include "compat/include/console_endpoint.h"
#include "compat/include/host_context.h"

static compat_console_endpoint *channel(void)
{
    compat_host_context *h=compat_host_context_current();
    return h?h->console_endpoint:NULL;
}
INT_PTR MvdmDosFaultDialog(INT_PTR abort,HINSTANCE image,LPCSTR name,HWND parent,DLGPROC proc,LPARAM arg)
{
    compat_console_endpoint *e=channel();
    BOOL held=e && !compat_console_window_modal(e,TRUE,1);
    INT_PTR choice=DialogBoxParamA(image,name,parent,proc,arg);
    if(held && choice!=abort && choice!=-1)compat_console_window_modal(e,FALSE,1);
    return choice;
}
BOOL WINAPI VDMConsoleOperation(DWORD op,LPVOID out)
{
    LONG v[4]={0};
    if(!out || op<VDM_IS_ICONIC || op>VDM_CLIENT_TO_SCREEN){
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);return FALSE;
    }
    if(op==VDM_CLIENT_TO_SCREEN)memcpy(v,out,sizeof(POINT));
    int ok=ntvdm_console_window_query(op-VDM_IS_ICONIC+CONSOLE_WINDOW_ICONIC,v);
    if(ok<0){
        HWND w=GetConsoleWindow();
        if(!w){SetLastError(ERROR_INVALID_WINDOW_HANDLE);return FALSE;}
        if(op==VDM_CLIENT_RECT)return GetClientRect(w,out);
        if(op==VDM_CLIENT_TO_SCREEN)return ClientToScreen(w,out);
        *(BOOL*)out=IsIconic(w);return TRUE;
    }
    if(ok)memcpy(out,v,op==VDM_CLIENT_RECT?sizeof(RECT):op==VDM_CLIENT_TO_SCREEN?sizeof(POINT):sizeof(BOOL));
    return ok;
}
int WINAPI ShowConsoleCursor(HANDLE output,BOOL visible)
{
    compat_host_context *host=compat_host_context_current();
    compat_console_endpoint *e=channel();
    LONG count;
    CONSOLE_CURSOR_INFO info;
    if(e && e->graphics && graphics_show_cursor(e->graphics,output,visible,&count))return count;
    if(!host || (e ? ntvdm_console_handle_kind(output)!=2 : !GetConsoleCursorInfo(output,&info))){
        SetLastError(ERROR_INVALID_HANDLE);return -1;
    }
    return InterlockedAdd(&host->text_cursor_count,visible?1:-1);
}
/* Only a process owning a real console may call console-server private functions.
   Remote endpoints have no menu, keyboard reservation or last-event command. */
static FARPROC console_proc(const char *name)
{
    if(!channel() && GetConsoleWindow()){
        FARPROC f=GetProcAddress(GetModuleHandleW(L"kernel32.dll"),name);
        if(f)return f;
    }
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return NULL;
}
HMENU WINAPI ConsoleMenuControl(HANDLE h,UINT lo,UINT hi)
{
    typedef HMENU (WINAPI *menu_fn)(HANDLE,UINT,UINT);
    menu_fn f=(menu_fn)console_proc("ConsoleMenuControl");
    return f?f(h,lo,hi):NULL;
}
BOOL WINAPI SetConsoleKeyShortcuts(BOOL enable,BYTE mask,APPKEY *keys,DWORD n)
{
    typedef BOOL (WINAPI *keys_fn)(BOOL,BYTE,APPKEY *,DWORD);
    keys_fn f=(keys_fn)console_proc("SetConsoleKeyShortcuts");
    return f && f(enable,mask,keys,n);
}
VOID WINAPI SetLastConsoleEventActive(void)
{
    FARPROC f=console_proc("SetLastConsoleEventActive");
    if(f){
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        ((void(WINAPI *)(void))f)();
    }
}
