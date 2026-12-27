#include "console_state.h"
#include <stdio.h>
#include "lib-win32/process-observation/console_members_interface.h"

struct ntvwm_exe_console_guard {
    HWND window;
    HANDLE stop,ready,thread;
    DWORD start_error;
    BOOL destroyed;
};
/* WinEvent delivers out-of-context notifications on the installing thread. */
static __declspec(thread) ntvwm_exe_console_guard *ntvwm_exe_event_guard;

DWORD ntvwm_exe_console_hide(HWND window)
{
    if(!window || !IsWindowVisible(window) || ShowWindowAsync(window,SW_HIDE))return 0;
    return GetLastError();
}
static void CALLBACK ntvwm_exe_carrier_event(HWINEVENTHOOK hook,DWORD kind,HWND w,LONG obj,LONG child,DWORD tid,DWORD time)
{
    (void)hook;(void)tid;(void)time;
    if(!ntvwm_exe_event_guard || w!=ntvwm_exe_event_guard->window || obj!=OBJID_WINDOW || child)return;
    if(kind==EVENT_OBJECT_SHOW)ntvwm_exe_console_hide(w);
    if(kind==EVENT_OBJECT_DESTROY)ntvwm_exe_event_guard->destroyed=TRUE;
}
static DWORD ntvwm_exe_guard_messages(ntvwm_exe_console_guard *g)
{
    MSG msg;
    DWORD count=g->stop ? 1 : 0;
    if(count){
        ntvwm_exe_console_hide(g->window);
        if(!SetEvent(g->ready))return GetLastError();
    }else{
        if(!FreeConsole())return GetLastError();
        if(IsWindow(g->window) && !PostMessageW(g->window,WM_CLOSE,0,0)){
            DWORD error=GetLastError();
            return IsWindow(g->window) && !g->destroyed ? error : 0;
        }
    }
    while(count || (!g->destroyed && IsWindow(g->window))){
        DWORD wait=MsgWaitForMultipleObjectsEx(count,count ? &g->stop : NULL,INFINITE,
            QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        if(count && wait==WAIT_OBJECT_0)return 0;
        if(wait!=WAIT_OBJECT_0+count)return wait==WAIT_FAILED ? GetLastError() : ERROR_INVALID_STATE;
        while(PeekMessageW(&msg,NULL,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT){PostQuitMessage((int)msg.wParam);return ERROR_OPERATION_ABORTED;}
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return 0;
}
static DWORD WINAPI ntvwm_exe_carrier_guard_thread(void *arg)
{
    ntvwm_exe_console_guard *g=arg,*saved=ntvwm_exe_event_guard;
    DWORD event=g->stop ? EVENT_OBJECT_SHOW : EVENT_OBJECT_DESTROY;
    MSG msg;
    PeekMessageW(&msg,NULL,0,0,PM_NOREMOVE);
    SetLastError(0);
    HWINEVENTHOOK hook=SetWinEventHook(event,event,NULL,ntvwm_exe_carrier_event,0,0,WINEVENT_OUTOFCONTEXT);
    if(hook){
        ntvwm_exe_event_guard=g;
        DWORD result=ntvwm_exe_guard_messages(g);
        UnhookWinEvent(hook);
        ntvwm_exe_event_guard=saved;
        return result;
    }
    g->start_error=GetLastError();
    if(!g->start_error)g->start_error=ERROR_GEN_FAILURE;
    return g->start_error;
}
DWORD ntvwm_exe_console_close(void)
{
    ntvwm_exe_console_guard owner={GetConsoleWindow()};
    return owner.window ? ntvwm_exe_carrier_guard_thread(&owner) : ERROR_INVALID_HANDLE;
}
void ntvwm_exe_console_guard_stop(ntvwm_exe_console_guard *g)
{
    if(!g)return;
    if(g->thread){
        if(!SetEvent(g->stop) || WaitForSingleObject(g->thread,INFINITE)!=WAIT_OBJECT_0)
            RaiseFailFastException(NULL,NULL,0);
        CloseHandle(g->thread);
    }
    if(g->stop)CloseHandle(g->stop);
    if(g->ready)CloseHandle(g->ready);
    HeapFree(GetProcessHeap(),0,g);
}
DWORD ntvwm_exe_console_guard_start(HWND window,ntvwm_exe_console_guard **out)
{
    *out=NULL;
    if(!window)return 0;
    ntvwm_exe_console_guard *g=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*g));
    if(!g)return ERROR_NOT_ENOUGH_MEMORY;
    g->window=window;
    g->stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(g->stop)g->ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(g->ready)g->thread=CreateThread(NULL,0,ntvwm_exe_carrier_guard_thread,g,0,NULL);
    HANDLE wait[]={g->ready,g->thread};
    DWORD result=g->thread ? WaitForMultipleObjects(2,wait,FALSE,INFINITE) : WAIT_FAILED;
    if(result==WAIT_OBJECT_0){*out=g;return 0;}
    DWORD error=result==WAIT_FAILED ? GetLastError() : g->start_error;
    ntvwm_exe_console_guard_stop(g);
    return error ? error : ERROR_OPERATION_ABORTED;
}
BOOL ntvwm_exe_console_quiescent(DWORD completed,BOOL *occupied)
{
    if(occupied)*occupied=FALSE;
    DWORD *members,count,self=GetCurrentProcessId();
    if(lib_win32_process_observation_console_members_read(16,65536,0,&members,&count))return FALSE;
    BOOL found=FALSE,busy=FALSE;
    for(DWORD i=0;i<count && !busy;i++){
        DWORD id=members[i];
        if(id==self){found=TRUE;continue;}
        if(id==completed && id)continue; /* Caller pins the exited target. */
        HANDLE peer=OpenProcess(SYNCHRONIZE,FALSE,id);
        if(!peer)busy=!id || GetLastError()!=ERROR_INVALID_PARAMETER;
        else{
            DWORD wait=WaitForSingleObject(peer,0);
            busy=wait!=WAIT_OBJECT_0;
            if(occupied && wait==WAIT_TIMEOUT)*occupied=TRUE;
            CloseHandle(peer);
        }
    }
    lib_win32_process_observation_console_members_release(members);
    return found && !busy;
}

static DWORD ntvwm_exe_enqueue(HANDLE h,INPUT_RECORD *keys,DWORD n)
{
    DWORD accepted;
    if(!WriteConsoleInputW(h,keys,n,&accepted))return GetLastError();
    return accepted==n ? 0 : ERROR_WRITE_FAULT;
}
/* SGR 1006 uses viewport-relative one-based coordinates. */
static DWORD ntvwm_exe_emit_mouse(HANDLE h,MOUSE_EVENT_RECORD mouse)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    HANDLE out=CreateFileW(L"CONOUT$",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(out==INVALID_HANDLE_VALUE)return GetLastError();
    DWORD error=GetConsoleScreenBufferInfo(out,&info) ? 0 : GetLastError();
    CloseHandle(out);
    if(error)return error;
    DWORD buttons=mouse.dwButtonState,flags=mouse.dwEventFlags,ctrl=mouse.dwControlKeyState;
    unsigned code=buttons&1 ? 0 : buttons&4 ? 1 : buttons&2 ? 2 : 0;
    BOOL released=!buttons && !flags;
    if(flags&MOUSE_MOVED)code=buttons ? 32+code : 35;
    if(flags&(MOUSE_WHEELED|MOUSE_HWHEELED))
        code=(flags&MOUSE_WHEELED ? 64 : 70)+((SHORT)HIWORD(buttons)<0);
    if(ctrl&SHIFT_PRESSED)code|=4;
    if(ctrl&(LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED))code|=8;
    if(ctrl&(LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED))code|=16;
    WCHAR text[40];
    int n=swprintf_s(text,ARRAYSIZE(text),L"\x1b[<%u;%d;%d%c",code,
        mouse.dwMousePosition.X-info.srWindow.Left+1,mouse.dwMousePosition.Y-info.srWindow.Top+1,released?'m':'M');
    if(n<=0)return ERROR_INVALID_DATA;
    INPUT_RECORD keys[ARRAYSIZE(text)]={0};
    for(int i=0;i<n;i++){
        keys[i].EventType=KEY_EVENT;
        keys[i].Event.KeyEvent.bKeyDown=TRUE;
        keys[i].Event.KeyEvent.wRepeatCount=1;
        keys[i].Event.KeyEvent.uChar.UnicodeChar=text[i];
    }
    return ntvwm_exe_enqueue(h,keys,(DWORD)n);
}
static DWORD ntvwm_exe_send_input(HANDLE h,INPUT_RECORD record,DWORD mode)
{
    BOOL vt=mode&ENABLE_VIRTUAL_TERMINAL_INPUT;
    if(vt && !(mode&ENABLE_MOUSE_INPUT) && record.EventType==MOUSE_EVENT)return ntvwm_exe_emit_mouse(h,record.Event.MouseEvent);
    KEY_EVENT_RECORD *k=&record.Event.KeyEvent;
    if(record.EventType==KEY_EVENT && k->bKeyDown){
        DWORD mod=k->dwControlKeyState;
        BOOL ctrl=mod&(LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED);
        BOOL alt=mod&(LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED);
        if(ctrl && !alt && (k->wVirtualKeyCode==VK_CANCEL ||
            (k->wVirtualKeyCode=='C' && (mode&ENABLE_PROCESSED_INPUT)))){
            DWORD event=k->wVirtualKeyCode==VK_CANCEL ? CTRL_BREAK_EVENT : CTRL_C_EVENT;
            if(event==CTRL_BREAK_EVENT && !FlushConsoleInputBuffer(h))return GetLastError();
            return GenerateConsoleCtrlEvent(event,0) ? 0 : GetLastError();
        }
        if(vt && alt && !ctrl && !k->uChar.UnicodeChar && k->wVirtualKeyCode<256){
            BYTE state[256]={0};
            WCHAR text[8];
            state[VK_SHIFT]=(mod&SHIFT_PRESSED) ? 128 : 0;
            state[VK_CAPITAL]=(mod&CAPSLOCK_ON)!=0;
            state[VK_NUMLOCK]=(mod&NUMLOCK_ON)!=0;
            state[k->wVirtualKeyCode]|=128;
            if(ToUnicodeEx(k->wVirtualKeyCode,k->wVirtualScanCode,state,text,ARRAYSIZE(text),4,GetKeyboardLayout(0))==1 && text[0]>=32)
                k->uChar.UnicodeChar=text[0];
        }
    }
    return ntvwm_exe_enqueue(h,&record,1);
}
DWORD ntvwm_exe_input_write(HANDLE input,const INPUT_RECORD *records,DWORD count,DWORD *written)
{
    DWORD mode;
    *written=0;
    while(*written<count){
        if(!GetConsoleMode(input,&mode))return GetLastError();
        DWORD error=ntvwm_exe_send_input(input,records[*written],mode);
        if(error)return error;
        ++*written;
    }
    return 0;
}

static DWORD ntvwm_exe_carrier_font(HANDLE h)
{
    CONSOLE_FONT_INFOEX font={sizeof(font)};
    font.dwFontSize=(COORD){2,4};
    font.FontFamily=FF_MODERN;
    font.FontWeight=FW_NORMAL;
    wcscpy_s(font.FaceName,LF_FACESIZE,L"Consolas");
    if(!SetCurrentConsoleFontEx(h,FALSE,&font))return GetLastError();
    return 0;
}
DWORD ntvwm_exe_console_initialize(void)
{
    HANDLE h=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_EXISTING,0,NULL);
    if(h==INVALID_HANDLE_VALUE)return GetLastError();
    DWORD error=ntvwm_exe_carrier_font(h);
    CloseHandle(h);
    return error;
}
static BOOL ntvwm_exe_same_rect(SMALL_RECT a,SMALL_RECT b)
{ return a.Left==b.Left && a.Top==b.Top && a.Right==b.Right && a.Bottom==b.Bottom; }
static BOOL ntvwm_exe_same_point(COORD a,COORD b)
{ return a.X==b.X && a.Y==b.Y; }

static DWORD ntvwm_exe_apply_ex(HANDLE h,CONSOLE_SCREEN_BUFFER_INFOEX value)
{
    ++value.srWindow.Right;
    ++value.srWindow.Bottom;
    return SetConsoleScreenBufferInfoEx(h,&value) ? 0 : GetLastError();
}
static DWORD ntvwm_exe_resize(HANDLE h,const CONSOLE_SCREEN_BUFFER_INFOEX *old,COORD size)
{
    if(ntvwm_exe_same_point(old->dwSize,size))return 0;
    if(old->srWindow.Right>=size.X || old->srWindow.Bottom>=size.Y){
        SMALL_RECT clipped={0,0,min(size.X-1,old->srWindow.Right),min(size.Y-1,old->srWindow.Bottom)};
        if(!SetConsoleWindowInfo(h,TRUE,&clipped))return GetLastError();
    }
    return SetConsoleScreenBufferSize(h,size) ? 0 : GetLastError();
}
static DWORD ntvwm_exe_seed_geometry(HANDLE h,const CONSOLE_SCREEN_BUFFER_INFOEX *goal)
{
    CONSOLE_SCREEN_BUFFER_INFOEX now={sizeof(now)};
    if(!GetConsoleScreenBufferInfoEx(h,&now))return GetLastError();
    if(memcmp(now.ColorTable,goal->ColorTable,sizeof(now.ColorTable))){
        memcpy(now.ColorTable,goal->ColorTable,sizeof(now.ColorTable));
        /* The EX setter alone takes exclusive right and bottom edges. */
        DWORD error=ntvwm_exe_apply_ex(h,now);
        if(error)return error;
        if(!GetConsoleScreenBufferInfoEx(h,&now))return GetLastError();
    }
    if(ntvwm_exe_resize(h,&now,goal->dwSize)){
        now.dwSize=goal->dwSize;
        now.srWindow=goal->srWindow;
        now.dwCursorPosition=goal->dwCursorPosition;
        DWORD error=ntvwm_exe_apply_ex(h,now);
        if(error)return error;
    }
    if(!SetConsoleTextAttribute(h,goal->wAttributes) ||
       (!ntvwm_exe_same_point(now.dwCursorPosition,goal->dwCursorPosition) && !SetConsoleCursorPosition(h,goal->dwCursorPosition)))
        return GetLastError();
    if(!GetConsoleScreenBufferInfoEx(h,&now))return GetLastError();
    if(!ntvwm_exe_same_rect(now.srWindow,goal->srWindow)){
        if(!SetConsoleWindowInfo(h,TRUE,&goal->srWindow)){
            now.srWindow=goal->srWindow;
            DWORD error=ntvwm_exe_apply_ex(h,now);
            if(error)return error;
        }
        if(!GetConsoleScreenBufferInfoEx(h,&now))return GetLastError();
    }
    if(!ntvwm_exe_same_rect(now.srWindow,goal->srWindow) || !ntvwm_exe_same_point(now.dwSize,goal->dwSize) ||
        !ntvwm_exe_same_point(now.dwCursorPosition,goal->dwCursorPosition))return ERROR_INVALID_PARAMETER;
    return 0;
}
DWORD ntvwm_exe_screen_apply(HANDLE h,const CONSOLE_SCREEN_BUFFER_INFOEX *info,const CONSOLE_CURSOR_INFO *cursor)
{
    SMALL_RECT r=info->srWindow;
    COORD p=info->dwCursorPosition,s=info->dwSize;
    if(r.Left<0 || r.Top<0 || r.Right<r.Left || r.Bottom<r.Top || r.Right>=s.X || r.Bottom>=s.Y ||
        p.X<0 || p.Y<0 || p.X>=s.X || p.Y>=s.Y || !cursor->dwSize || cursor->dwSize>100)return ERROR_INVALID_DATA;
    DWORD error=ntvwm_exe_seed_geometry(h,info);
    if(error==ERROR_INVALID_PARAMETER && !ntvwm_exe_carrier_font(h))error=ntvwm_exe_seed_geometry(h,info);
    if(error)return error;
    return SetConsoleCursorInfo(h,cursor) ? 0 : GetLastError();
}

COORD ntvwm_exe_cell_tile(DWORD width,DWORD offset,DWORD capacity,SMALL_RECT *r)
{
    DWORD x=offset%width,y=offset/width;
    DWORD cols=min(capacity,width-x),rows=cols==width ? capacity/width : 1;
    *r=(SMALL_RECT){(SHORT)x,(SHORT)y,(SHORT)(x+cols-1),(SHORT)(y+rows-1)};
    return (COORD){(SHORT)cols,(SHORT)rows};
}
DWORD ntvwm_exe_cells_write(HANDLE h,DWORD offset,const CHAR_INFO *cells,DWORD count)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if(!cells || !count)return ERROR_INVALID_PARAMETER;
    if(!GetConsoleScreenBufferInfo(h,&info))return GetLastError();
    DWORD width=info.dwSize.X,total=width*info.dwSize.Y;
    if(offset>=total || count>total-offset)return ERROR_INVALID_PARAMETER;
    if(count>width-offset%width && (offset%width || count%width))return ERROR_INVALID_PARAMETER;
    for(DWORD i=0;i<count;){
        SMALL_RECT expected;
        COORD size=ntvwm_exe_cell_tile(width,offset+i,min(count-i,NTVWM_EXE_TRANSFER_CELLS),&expected);
        SMALL_RECT area=expected;
        if(!WriteConsoleOutputW(h,cells+i,size,(COORD){0},&area))return GetLastError();
        if(!ntvwm_exe_same_rect(area,expected))return ERROR_WRITE_FAULT;
        i+=size.X*size.Y;
    }
    return 0;
}
void ntvwm_exe_capture_end(ntvwm_exe_capture *c)
{
    if(c->buffer && c->buffer!=INVALID_HANDLE_VALUE)CloseHandle(c->buffer);
    c->buffer=NULL;
}
DWORD ntvwm_exe_capture_adopt(ntvwm_exe_capture *c,HANDLE h)
{
    *c=(ntvwm_exe_capture){.buffer=h,.info={sizeof(c->info)}};
    if(GetConsoleScreenBufferInfoEx(h,&c->info) && GetConsoleCursorInfo(h,&c->cursor))return 0;
    DWORD error=GetLastError();
    ntvwm_exe_capture_end(c);
    return error;
}
DWORD ntvwm_exe_capture_begin(ntvwm_exe_capture *c)
{
    HANDLE h=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_EXISTING,0,NULL);
    return h==INVALID_HANDLE_VALUE ? GetLastError() : ntvwm_exe_capture_adopt(c,h);
}
DWORD ntvwm_exe_capture_read(ntvwm_exe_capture *c,DWORD offset,CHAR_INFO *cells,DWORD capacity,DWORD *count)
{
    *count=0;
    SMALL_RECT r=c->info.srWindow;
    DWORD width=c->viewport?r.Right-r.Left+1:c->info.dwSize.X;
    DWORD total=width*(c->viewport?r.Bottom-r.Top+1:c->info.dwSize.Y);
    if(offset>=total || !cells || !capacity)return ERROR_INVALID_PARAMETER;
    SMALL_RECT expected;
    COORD tile=ntvwm_exe_cell_tile(width,offset,min(total-offset,capacity),&expected);
    if(c->viewport){
        expected.Left+=r.Left;expected.Right+=r.Left;
        expected.Top+=r.Top;expected.Bottom+=r.Top;
    }
    SMALL_RECT area=expected;
    BOOL read=ReadConsoleOutputW(c->buffer,cells,tile,(COORD){0},&area);
    DWORD error=read ? 0 : GetLastError();
    CONSOLE_SCREEN_BUFFER_INFO actual;
    if(!GetConsoleScreenBufferInfo(c->buffer,&actual))return read ? GetLastError() : error;
    if(!ntvwm_exe_same_point(actual.dwSize,c->info.dwSize) || !ntvwm_exe_same_rect(actual.srWindow,c->info.srWindow))
        return ERROR_RETRY;
    if(!read)return error;
    if(!ntvwm_exe_same_rect(area,expected))return ERROR_READ_FAULT;
    *count=(DWORD)tile.X*tile.Y;
    return 0;
}
