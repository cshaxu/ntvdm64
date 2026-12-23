#include <conapi.h>
#include <conroute.h>
#include "compat/include/console_endpoint.h"

INT_PTR MvdmDosFaultDialog(INT_PTR stop,HINSTANCE module,LPCSTR resource,HWND owner,DLGPROC fn,LPARAM data)
{
    compat_console_endpoint *ctx=compat_console_current();
    BOOL modal=ctx && compat_console_window_modal(ctx,TRUE,1)==0;
    INT_PTR rc=DialogBoxParamA(module,resource,owner,fn,data);
    if(modal && rc!=-1 && rc!=stop)compat_console_window_modal(ctx,FALSE,1);
    return rc;
}
BOOL WINAPI VDMConsoleOperation(DWORD code,PVOID data)
{
    LONG result[4]={0};
    if(!data || code<VDM_IS_ICONIC || code>VDM_CLIENT_TO_SCREEN){
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return FALSE;
    }
    if(code==VDM_CLIENT_TO_SCREEN)memcpy(result,data,sizeof(POINT));
    int rc=ntvdm_console_window_query(CONSOLE_WINDOW_ICONIC+code-VDM_IS_ICONIC,result);
    if(rc>=0){
        if(rc)memcpy(data,result,code==VDM_CLIENT_RECT?sizeof(RECT):code==VDM_IS_ICONIC?sizeof(BOOL):sizeof(POINT));
        return rc;
    }
    HWND window=GetConsoleWindow();
    if(!window){SetLastError(ERROR_INVALID_WINDOW_HANDLE);return FALSE;}
    if(code==VDM_CLIENT_TO_SCREEN)return ClientToScreen(window,data);
    if(code==VDM_CLIENT_RECT)return GetClientRect(window,data);
    *(BOOL *)data=IsIconic(window);
    return TRUE;
}
int WINAPI ShowConsoleCursor(HANDLE screen,BOOL on)
{
    compat_host_context *ctx=compat_host_context_current();
    compat_console_endpoint *channel=ctx?ctx->console_endpoint:NULL;
    LONG result;
    CONSOLE_CURSOR_INFO cursor;
    if(channel && channel->graphics && graphics_show_cursor(channel->graphics,screen,on,&result))return result;
    if(ctx && (channel?ntvdm_console_handle_kind(screen)==2:GetConsoleCursorInfo(screen,&cursor)))
        return InterlockedAdd(&ctx->text_cursor_count,on?1:-1);
    SetLastError(ERROR_INVALID_HANDLE);
    return -1;
}
static FARPROC local_console(LPCSTR function)
{
    FARPROC proc=compat_console_current() || !GetConsoleWindow()?NULL:
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"),function);
    if(!proc)SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return proc;
}
HMENU WINAPI ConsoleMenuControl(HANDLE screen,UINT first,UINT last)
{
    typedef HMENU (WINAPI *Menu)(HANDLE,UINT,UINT);
    Menu proc=(Menu)local_console("ConsoleMenuControl");
    return proc?proc(screen,first,last):NULL;
}
BOOL WINAPI SetConsoleKeyShortcuts(BOOL on,BYTE mask,APPKEY *list,DWORD count)
{
    typedef BOOL (WINAPI *Shortcut)(BOOL,BYTE,APPKEY *,DWORD);
    Shortcut proc=(Shortcut)local_console("SetConsoleKeyShortcuts");
    return proc && proc(on,mask,list,count);
}
void WINAPI SetLastConsoleEventActive(void)
{
    typedef VOID (WINAPI *Activate)(void);
    Activate activate=(Activate)local_console("SetLastConsoleEventActive");
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    if(activate)activate();
}
