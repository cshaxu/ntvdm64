#define MVDM_CONSOLE_API_IMPLEMENTATION
#include "compat/console/console_win32_interface.h"
#include "compat/console/console_endpoint_interface.h"

typedef compat_console_io_state compat_console_state;
static BOOL compat_console_invalid_argument(void){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
static compat_console_state *compat_console_snapshot(void)
{
    compat_console_endpoint *ep=compat_console_current();
    if(ep->channel.failure){SetLastError(ep->channel.failure);return NULL;}
    return &ep->dos;
}
/* Only the XP copyConsoleToRegen path reads this immutable handoff. */
BOOL WINAPI MvdmReadConsoleOutputA(HANDLE h,CHAR_INFO *buf,COORD size,COORD pos,SMALL_RECT *r)
{
    if(compat_console_handle_kind(h)!=2)return ReadConsoleOutputA(h,buf,size,pos,r);
    compat_console_state *s=compat_console_snapshot();
    if(!s)return FALSE;
    if(!buf || !r || pos.X<0 || pos.Y<0 || pos.X>=size.X || pos.Y>=size.Y)return compat_console_invalid_argument();
    compat_console_endpoint *ep=compat_console_current();
    SMALL_RECT b={max(r->Left,0),max(r->Top,0),(SHORT)min(r->Right,min(s->width,r->Left+size.X-pos.X)-1),
        (SHORT)min(r->Bottom,min(s->height,r->Top+size.Y-pos.Y)-1)};
    if(b.Left>b.Right || b.Top>b.Bottom)return compat_console_invalid_argument();
    for(int y=b.Top;y<=b.Bottom;y++){
        CHAR_INFO *row=buf+(y-r->Top+pos.Y)*size.X+pos.X+(b.Left-r->Left);
        int src=ep->first_row+y;
        for(int x=b.Left;x<=b.Right;x++)*row++=src<ep->inherited_rows && x<80 ?
            ((CHAR_INFO *)ep->inherited.cells)[src*80+x]:(CHAR_INFO){.Char.AsciiChar=' ',.Attributes=(WORD)s->attribute};
    }
    *r=b;
    return TRUE;
}
static BOOL compat_console_fill(COORD at,DWORD n,LPDWORD count,BYTE field,BYTE value)
{
    compat_host_context *ctx=compat_host_context_current();
    if(!ctx->presentation_text_storage || (UINT)at.X>=ctx->columns || (UINT)at.Y>=ctx->rows)return compat_console_invalid_argument();
    unsigned start=at.Y*ctx->columns+at.X,step=ctx->bytes/ctx->columns/ctx->rows;
    if(field>=step)return compat_console_invalid_argument();
    n=min(n,ctx->columns*ctx->rows-start);
    for(DWORD i=0;i<n;i++)ctx->presentation_text_storage[(start+i)*step+field]=value;
    if(count)*count=n;
    return TRUE;
}
BOOL WINAPI MvdmFillConsoleOutputCharacterA(HANDLE h,CHAR value,DWORD len,COORD at,LPDWORD count)
{
    return compat_console_handle_kind(h)==2?compat_console_fill(at,len,count,0,value):FillConsoleOutputCharacterA(h,value,len,at,count);
}
BOOL WINAPI MvdmFillConsoleOutputAttribute(HANDLE h,WORD value,DWORD len,COORD at,LPDWORD count)
{
    return compat_console_handle_kind(h)==2?compat_console_fill(at,len,count,1,(BYTE)value):FillConsoleOutputAttribute(h,value,len,at,count);
}
BOOL WINAPI MvdmSetConsoleCursorPosition(HANDLE h,COORD p)
{
    if(compat_console_handle_kind(h)!=2)return SetConsoleCursorPosition(h,p);
    compat_console_state *s=compat_console_snapshot();if(!s)return FALSE;
    if(p.X<0 || p.Y<0 || p.X>=s->width || p.Y>=s->height)return compat_console_invalid_argument();
    s->x=p.X;s->y=p.Y;return TRUE;
}
BOOL WINAPI MvdmSetConsoleScreenBufferSize(HANDLE h,COORD n)
{
    if(compat_console_handle_kind(h)!=2)return SetConsoleScreenBufferSize(h,n);
    compat_console_state *s=compat_console_snapshot();if(!s)return FALSE;
    if(n.X<1 || n.Y<1)return compat_console_invalid_argument();
    if(s->x>=n.X)s->x=0;
    if(s->y>=n.Y){
        compat_console_endpoint *ep=compat_console_current();
        ep->first_row=(SHORT)min(ep->inherited_rows,ep->first_row+s->y-n.Y+1);s->y=n.Y-1;
    }
    s->width=n.X;s->height=n.Y;
    s->right=min(s->right,n.X-1);s->bottom=min(s->bottom,n.Y-1);
    s->left=min(s->left,s->right);s->top=min(s->top,s->bottom);
    return TRUE;
}
BOOL WINAPI MvdmSetConsoleWindowInfo(HANDLE h,BOOL absolute,const SMALL_RECT *r)
{
    if(compat_console_handle_kind(h)!=2)return SetConsoleWindowInfo(h,absolute,r);
    compat_console_state *s=compat_console_snapshot();if(!s)return FALSE;
    if(!r || !absolute || r->Left<0 || r->Top<0 || r->Right>=s->width || r->Bottom>=s->height ||
        r->Left>r->Right || r->Top>r->Bottom)return compat_console_invalid_argument();
    s->left=r->Left;s->top=r->Top;s->right=r->Right;s->bottom=r->Bottom;return TRUE;
}
BOOL WINAPI MvdmSetConsoleCursorInfo(HANDLE h,const CONSOLE_CURSOR_INFO *p)
{
    if(compat_console_handle_kind(h)!=2)return SetConsoleCursorInfo(h,p);
    compat_console_state *s=compat_console_snapshot();if(!s)return FALSE;
    if(!p || !p->dwSize || p->dwSize>100)return compat_console_invalid_argument();
    s->cursor_size=p->dwSize;s->cursor_visible=!!p->bVisible;return TRUE;
}
BOOL WINAPI MvdmGetConsoleCursorInfo(HANDLE h,CONSOLE_CURSOR_INFO *p)
{
    if(compat_console_handle_kind(h)!=2)return GetConsoleCursorInfo(h,p);
    compat_console_state *s=compat_console_snapshot();if(!s)return FALSE;
    if(!p)return compat_console_invalid_argument();
    *p=(CONSOLE_CURSOR_INFO){s->cursor_size,(BOOL)s->cursor_visible};return TRUE;
}
BOOL WINAPI MvdmGetConsoleScreenBufferInfo(HANDLE h,CONSOLE_SCREEN_BUFFER_INFO *p)
{
    if(compat_console_handle_kind(h)!=2)return GetConsoleScreenBufferInfo(h,p);
    compat_console_state *s=compat_console_snapshot();if(!s)return FALSE;
    if(!p)return compat_console_invalid_argument();
    *p=(CONSOLE_SCREEN_BUFFER_INFO){{(SHORT)s->width,(SHORT)s->height},{(SHORT)s->x,(SHORT)s->y},
        (WORD)s->attribute,{(SHORT)s->left,(SHORT)s->top,(SHORT)s->right,(SHORT)s->bottom},
        {(SHORT)s->max_width,(SHORT)s->max_height}};
    return TRUE;
}
BOOL WINAPI MvdmSetConsoleMode(HANDLE h,DWORD mode)
{
    DWORD kind=compat_console_handle_kind(h);
    if(!kind)return SetConsoleMode(h,mode);
    compat_console_state *s=compat_console_snapshot();if(!s)return FALSE;
    if(kind==1)s->input=mode;else s->character=mode;
    return TRUE;
}
BOOL WINAPI MvdmGetConsoleMode(HANDLE h,LPDWORD out)
{
    DWORD kind=compat_console_handle_kind(h);
    if(!kind)return GetConsoleMode(h,out);
    compat_console_state *s=compat_console_snapshot();if(!s)return FALSE;
    if(!out)return compat_console_invalid_argument();
    *out=kind==1?s->input:s->character;return TRUE;
}
BOOL WINAPI MvdmGetCurrentConsoleFont(HANDLE h,BOOL maxSize,CONSOLE_FONT_INFO *p)
{
    if(compat_console_handle_kind(h)!=2)return GetCurrentConsoleFont(h,maxSize,p);
    compat_console_state *s=compat_console_snapshot();if(!s)return FALSE;
    if(!p || !s->pointer_y)return compat_console_invalid_argument();
    *p=(CONSOLE_FONT_INFO){0,{8,s->pointer_y}};return TRUE;
}
COORD WINAPI MvdmGetConsoleFontSize(HANDLE h,DWORD font)
{
    if(compat_console_handle_kind(h)!=2)return GetConsoleFontSize(h,font);
    if(font){compat_console_invalid_argument();return (COORD){0};}
    CONSOLE_FONT_INFO f;
    return MvdmGetCurrentConsoleFont(h,TRUE,&f)?f.dwFontSize:(COORD){0};
}
UINT WINAPI MvdmGetConsoleCP(void){return compat_console_current()?compat_console_current()->dos.count:GetConsoleCP();}
UINT WINAPI MvdmGetConsoleOutputCP(void){return compat_console_current()?compat_console_current()->dos.mode:GetConsoleOutputCP();}
