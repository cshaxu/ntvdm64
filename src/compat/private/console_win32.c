#define MVDM_CONSOLE_API_IMPLEMENTATION
#include "compat/include/console_win32.h"
#include "compat/include/console_endpoint.h"
#include <string.h>

static BOOL send_request(console_io_request *q,console_io_state *s,void *data,DWORD bytes)
{
    DWORD error=endpoint_call(compat_console_current(),q,s,data,bytes);
    if(error) SetLastError(error);
    return error==0;
}
static BOOL change(DWORD op,console_io_state state)
{
    console_io_request q={.operation=op,.state=state};
    return send_request(&q,NULL,NULL,0);
}
static BOOL transfer(DWORD op,console_io_state state,LPDWORD count,const void *data,DWORD length)
{
    console_io_request q={.operation=op,.state=state,.bytes=length,.data=(BYTE *)data};
    console_io_state s;
    BOOL ok=send_request(&q,&s,NULL,0);
    if(count)*count=ok?s.count:0;
    return ok;
}
static BOOL invalid(void)
{
    SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
}
static SMALL_RECT region(console_io_state s)
{
    return (SMALL_RECT){(SHORT)s.left,(SHORT)s.top,(SHORT)s.right,(SHORT)s.bottom};
}
static BOOL cells(DWORD op,CHAR_INFO *p,COORD size,COORD pos,SMALL_RECT *r)
{
    BOOL write=op==CONSOLE_IO_WRITE_CELLS_A;
    if(!p || !r || pos.X<0 || pos.Y<0 || pos.X>=size.X || pos.Y>=size.Y)return invalid();
    int w=min(r->Right-r->Left+1,size.X-pos.X),h=min(r->Bottom-r->Top+1,size.Y-pos.Y);
    if(w<=0 || h<=0)return invalid();
    CHAR_INFO tile[CONSOLE_IO_TILE_BYTES/sizeof(CHAR_INFO)];
    int step=max(1,(int)_countof(tile)/w);
    SMALL_RECT result={0};
    p+=pos.Y*size.X+pos.X;
    for(int y=0;y<h;y+=step){
        int lines=min(step,h-y),top=r->Top+y;
        for(int x=0;x<w;x+=(int)_countof(tile)){
            int width=min((int)_countof(tile),w-x),left=r->Left+x;
            DWORD bytes=(DWORD)(width*lines*sizeof(CHAR_INFO));
            console_io_request q={.operation=op,.state={.width=width,.height=lines,
                .left=left,.top=top,.right=left+width-1,.bottom=top+lines-1}};
            if(write){
                for(int j=0;j<lines;j++)memcpy(tile+j*width,p+(y+j)*size.X+x,width*sizeof(CHAR_INFO));
                q.data=(BYTE *)tile;
                q.bytes=bytes;
            }
            console_io_state s=q.state;
            if(!send_request(&q,&s,tile,bytes)){
                if(!x && !y)*r=region(s);
                return FALSE;
            }
            if(!y && !x)result=region(s);
            if(s.bottom<s.top || s.right<s.left)break;
            if(s.top<top || s.bottom>=top+lines || s.left<left || s.right>=left+width)return invalid();
            if(!write)for(int j=s.top;j<=s.bottom;j++){
                memcpy(p+(j-r->Top)*size.X+(s.left-r->Left),tile+(j-top)*width+(s.left-left),
                       (s.right-s.left+1)*sizeof(CHAR_INFO));
            }
            result.Right=(SHORT)s.right;
            result.Bottom=(SHORT)s.bottom;
            if(s.right<left+width-1)break;
        }
        if(result.Bottom<top+lines-1)break;
    }
    *r=result;
    return TRUE;
}
BOOL WINAPI MvdmWriteConsoleA(HANDLE h,const void *p,DWORD n,LPDWORD written,LPVOID unused)
{
    if(ntvdm_console_handle_kind(h)!=2)return WriteConsoleA(h,p,n,written,unused);
    if(unused || (!p && n))return invalid();
    return transfer(CONSOLE_IO_WRITE,(console_io_state){0},written,p,n);
}
BOOL WINAPI MvdmSetConsoleCursorPosition(HANDLE h,COORD pos)
{
    if(ntvdm_console_handle_kind(h)!=2)return SetConsoleCursorPosition(h,pos);
    return change(CONSOLE_IO_CURSOR_POSITION,(console_io_state){.x=pos.X,.y=pos.Y});
}
BOOL WINAPI MvdmSetConsoleScreenBufferSize(HANDLE h,COORD size)
{
    if(ntvdm_console_handle_kind(h)!=2)return SetConsoleScreenBufferSize(h,size);
    return change(CONSOLE_IO_BUFFER_SIZE,(console_io_state){.width=size.X,.height=size.Y});
}
BOOL WINAPI MvdmSetConsoleWindowInfo(HANDLE h,BOOL absolute,const SMALL_RECT *r)
{
    if(ntvdm_console_handle_kind(h)!=2)return SetConsoleWindowInfo(h,absolute,r);
    if(!r)return invalid();
    return change(CONSOLE_IO_WINDOW_RECT,(console_io_state){.mode=!!absolute,
        .left=r->Left,.top=r->Top,.right=r->Right,.bottom=r->Bottom});
}
BOOL WINAPI MvdmSetConsoleCursorInfo(HANDLE h,const CONSOLE_CURSOR_INFO *cursor)
{
    if(ntvdm_console_handle_kind(h)!=2)return SetConsoleCursorInfo(h,cursor);
    if(!cursor)return invalid();
    return change(CONSOLE_IO_CURSOR_INFO,(console_io_state){.cursor_size=cursor->dwSize,.cursor_visible=!!cursor->bVisible});
}
BOOL WINAPI MvdmGetConsoleCursorInfo(HANDLE h,CONSOLE_CURSOR_INFO *cursor)
{
    if(ntvdm_console_handle_kind(h)!=2)return GetConsoleCursorInfo(h,cursor);
    if(!cursor)return invalid();
    console_io_request q={.operation=CONSOLE_IO_GET_CURSOR_INFO};
    console_io_state s;
    if(!send_request(&q,&s,NULL,0))return FALSE;
    *cursor=(CONSOLE_CURSOR_INFO){s.cursor_size,(BOOL)s.cursor_visible};
    return TRUE;
}
BOOL WINAPI MvdmGetConsoleScreenBufferInfo(HANDLE h,CONSOLE_SCREEN_BUFFER_INFO *info)
{
    if(ntvdm_console_handle_kind(h)!=2)return GetConsoleScreenBufferInfo(h,info);
    if(!info)return invalid();
    console_io_request q={.operation=CONSOLE_IO_SCREEN_INFO};
    console_io_state s;
    if(!send_request(&q,&s,NULL,0))return FALSE;
    info->dwSize=(COORD){(SHORT)s.width,(SHORT)s.height};
    info->dwCursorPosition=(COORD){(SHORT)s.x,(SHORT)s.y};
    info->wAttributes=(WORD)s.attribute;
    info->srWindow=region(s);
    info->dwMaximumWindowSize=(COORD){(SHORT)s.max_width,(SHORT)s.max_height};
    return TRUE;
}
BOOL WINAPI MvdmFillConsoleOutputCharacterA(HANDLE h,CHAR ch,DWORD n,COORD pos,LPDWORD written)
{
    if(ntvdm_console_handle_kind(h)!=2)return FillConsoleOutputCharacterA(h,ch,n,pos,written);
    return transfer(CONSOLE_IO_FILL_CHARACTER,(console_io_state){.x=pos.X,.y=pos.Y,.character=(BYTE)ch,.count=n},written,NULL,0);
}
BOOL WINAPI MvdmFillConsoleOutputAttribute(HANDLE h,WORD attr,DWORD n,COORD pos,LPDWORD written)
{
    if(ntvdm_console_handle_kind(h)!=2)return FillConsoleOutputAttribute(h,attr,n,pos,written);
    return transfer(CONSOLE_IO_FILL_ATTRIBUTE,(console_io_state){.x=pos.X,.y=pos.Y,.attribute=attr,.count=n},written,NULL,0);
}
BOOL WINAPI MvdmSetConsoleMode(HANDLE h,DWORD mode)
{
    DWORD kind=ntvdm_console_handle_kind(h);
    if(!kind)return SetConsoleMode(h,mode);
    return change(CONSOLE_IO_SET_MODE,(console_io_state){.input=kind==1,.mode=mode});
}
BOOL WINAPI MvdmGetConsoleMode(HANDLE h,LPDWORD mode)
{
    DWORD kind=ntvdm_console_handle_kind(h);
    if(!kind)return GetConsoleMode(h,mode);
    if(!mode)return invalid();
    console_io_request q={.operation=CONSOLE_IO_GET_MODE,.state={.input=kind==1}};
    console_io_state s;
    if(!send_request(&q,&s,NULL,0))return FALSE;
    *mode=s.mode;
    return TRUE;
}
BOOL WINAPI MvdmGetCurrentConsoleFont(HANDLE h,BOOL maximum,CONSOLE_FONT_INFO *font)
{
    if(ntvdm_console_handle_kind(h)!=2)return GetCurrentConsoleFont(h,maximum,font);
    if(!font)return invalid();
    console_io_request q={.operation=CONSOLE_IO_CURRENT_FONT,.state={.mode=!!maximum}};
    console_io_state s;
    if(!send_request(&q,&s,NULL,0))return FALSE;
    *font=(CONSOLE_FONT_INFO){s.count,{(SHORT)s.x,(SHORT)s.y}};
    return TRUE;
}
COORD WINAPI MvdmGetConsoleFontSize(HANDLE h,DWORD index)
{
    if(ntvdm_console_handle_kind(h)!=2)return GetConsoleFontSize(h,index);
    console_io_request q={.operation=CONSOLE_IO_FONT_SIZE,.state={.count=index}};
    console_io_state s;
    if(!send_request(&q,&s,NULL,0))return (COORD){0};
    return (COORD){(SHORT)s.x,(SHORT)s.y};
}
UINT WINAPI MvdmGetConsoleCP(void)
{
    if(!compat_console_current())return GetConsoleCP();
    console_io_request q={.operation=CONSOLE_IO_CODE_PAGE,.state={.input=1}};
    console_io_state s;
    return send_request(&q,&s,NULL,0)?s.count:0;
}
UINT WINAPI MvdmGetConsoleOutputCP(void)
{
    if(!compat_console_current())return GetConsoleOutputCP();
    console_io_request q={.operation=CONSOLE_IO_CODE_PAGE};
    console_io_state s;
    return send_request(&q,&s,NULL,0)?s.count:0;
}
BOOL WINAPI MvdmReadConsoleOutputA(HANDLE h,CHAR_INFO *p,COORD size,COORD origin,SMALL_RECT *rect)
{
    if(ntvdm_console_handle_kind(h)!=2)return ReadConsoleOutputA(h,p,size,origin,rect);
    return cells(CONSOLE_IO_READ_CELLS_A,(CHAR_INFO *)p,size,origin,rect);
}
BOOL WINAPI MvdmWriteConsoleOutputA(HANDLE h,const CHAR_INFO *p,COORD size,COORD origin,SMALL_RECT *rect)
{
    if(ntvdm_console_handle_kind(h)!=2)return WriteConsoleOutputA(h,p,size,origin,rect);
    return cells(CONSOLE_IO_WRITE_CELLS_A,(CHAR_INFO *)p,size,origin,rect);
}
