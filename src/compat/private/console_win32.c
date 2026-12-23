#define MVDM_CONSOLE_API_IMPLEMENTATION
#include "compat/include/console_win32.h"
#include "compat/include/console_endpoint.h"

typedef console_io_state State;
static BOOL invalid_argument(void){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
static BOOL operation(DWORD code,State in,State *out,void *tile,DWORD size)
{
    console_io_request req={.operation=code,.state=in};
    if(code==CONSOLE_IO_WRITE || code==CONSOLE_IO_WRITE_CELLS_A){
        req.data=tile;
        req.bytes=size;
    }
    DWORD rc=endpoint_call(compat_console_current(),&req,out,code==CONSOLE_IO_WRITE?NULL:tile,code==CONSOLE_IO_WRITE?0:size);
    if(rc)SetLastError(rc);
    return rc==0;
}
static BOOL set_state(DWORD op,State s){return operation(op,s,NULL,NULL,0);}
static BOOL report_count(DWORD code,State s,LPDWORD count,const void *data,DWORD bytes)
{
    State result;
    BOOL success=operation(code,s,&result,(void *)data,bytes);
    if(count)*count=success?result.count:0;
    return success;
}
static SMALL_RECT box_of(const State *s)
{ return (SMALL_RECT){(SHORT)s->left,(SHORT)s->top,(SHORT)s->right,(SHORT)s->bottom}; }
static BOOL copy_cells(BOOL write,CHAR_INFO *grid,COORD extent,COORD origin,SMALL_RECT *area)
{
    if(!grid || !area || origin.X<0 || origin.Y<0)return invalid_argument();
    int cols=min(extent.X-origin.X,area->Right-area->Left+1);
    int rows=min(extent.Y-origin.Y,area->Bottom-area->Top+1);
    if(cols<1 || rows<1)return invalid_argument();
    enum { capacity=CONSOLE_IO_TILE_BYTES/sizeof(CHAR_INFO) };
    CHAR_INFO block[capacity];
    SMALL_RECT actual={0};
    int step=max(1,capacity/cols);
    grid+=origin.X+extent.X*origin.Y;
    for(int y=0;y<rows;y+=step){
        int height=min(rows-y,step),top=area->Top+y;
        for(int x=0;x<cols;x+=capacity){
            int width=min(cols-x,capacity),left=area->Left+x;
            State tile={.width=width,.height=height,.left=left,.top=top,
                .right=left+width-1,.bottom=top+height-1},r=tile;
            CHAR_INFO *base=grid+extent.X*y+x;
            if(write)for(int j=0;j<height;j++)memcpy(block+j*width,base+j*extent.X,width*sizeof *grid);
            BOOL ok=operation(write?CONSOLE_IO_WRITE_CELLS_A:CONSOLE_IO_READ_CELLS_A,tile,&r,
                block,(DWORD)(height*width*sizeof *grid));
            if(!x && !y)actual=box_of(&r);
            if(!ok){
                if(!x && !y)*area=actual;
                return FALSE;
            }
            if(r.left>r.right || r.top>r.bottom)break;
            if(r.top<top || r.left<left || r.bottom>tile.bottom || r.right>tile.right)return invalid_argument();
            if(!write){
                int dx=r.left-left;
                for(int k=r.top-top;k<=r.bottom-top;k++)
                    memcpy(base+k*extent.X+dx,block+k*width+dx,(r.right-r.left+1)*sizeof *grid);
            }
            actual.Right=(SHORT)r.right;
            actual.Bottom=(SHORT)r.bottom;
            if(r.right<tile.right)break;
        }
        if(actual.Bottom<top+height-1)break;
    }
    *area=actual;
    return TRUE;
}
BOOL WINAPI MvdmReadConsoleOutputA(HANDLE h,CHAR_INFO *buf,COORD size,COORD pos,SMALL_RECT *r)
{
    return ntvdm_console_handle_kind(h)==2?copy_cells(FALSE,buf,size,pos,r):ReadConsoleOutputA(h,buf,size,pos,r);
}
BOOL WINAPI MvdmWriteConsoleOutputA(HANDLE h,const CHAR_INFO *buf,COORD size,COORD pos,SMALL_RECT *r)
{
    return ntvdm_console_handle_kind(h)==2?copy_cells(TRUE,(CHAR_INFO *)buf,size,pos,r):WriteConsoleOutputA(h,buf,size,pos,r);
}
BOOL WINAPI MvdmWriteConsoleA(HANDLE h,const void *buf,DWORD len,LPDWORD count,LPVOID reserved)
{
    if(ntvdm_console_handle_kind(h)!=2)return WriteConsoleA(h,buf,len,count,reserved);
    return reserved || (!buf && len)?invalid_argument():report_count(CONSOLE_IO_WRITE,(State){0},count,buf,len);
}
BOOL WINAPI MvdmFillConsoleOutputCharacterA(HANDLE h,CHAR value,DWORD len,COORD at,LPDWORD count)
{
    if(ntvdm_console_handle_kind(h)!=2)return FillConsoleOutputCharacterA(h,value,len,at,count);
    State s={.x=at.X,.y=at.Y,.character=(BYTE)value,.count=len};
    return report_count(CONSOLE_IO_FILL_CHARACTER,s,count,NULL,0);
}
BOOL WINAPI MvdmFillConsoleOutputAttribute(HANDLE h,WORD value,DWORD len,COORD at,LPDWORD count)
{
    if(ntvdm_console_handle_kind(h)!=2)return FillConsoleOutputAttribute(h,value,len,at,count);
    State s={.x=at.X,.y=at.Y,.attribute=value,.count=len};
    return report_count(CONSOLE_IO_FILL_ATTRIBUTE,s,count,NULL,0);
}
BOOL WINAPI MvdmSetConsoleCursorPosition(HANDLE h,COORD p)
{
    return ntvdm_console_handle_kind(h)==2?set_state(CONSOLE_IO_CURSOR_POSITION,(State){.x=p.X,.y=p.Y}):
        SetConsoleCursorPosition(h,p);
}
BOOL WINAPI MvdmSetConsoleScreenBufferSize(HANDLE h,COORD dim)
{
    return ntvdm_console_handle_kind(h)==2?set_state(CONSOLE_IO_BUFFER_SIZE,(State){.width=dim.X,.height=dim.Y}):
        SetConsoleScreenBufferSize(h,dim);
}
BOOL WINAPI MvdmSetConsoleWindowInfo(HANDLE h,BOOL absolute,const SMALL_RECT *box)
{
    if(ntvdm_console_handle_kind(h)!=2)return SetConsoleWindowInfo(h,absolute,box);
    if(!box)return invalid_argument();
    State s={.left=box->Left,.top=box->Top,.right=box->Right,.bottom=box->Bottom,.mode=absolute!=0};
    return set_state(CONSOLE_IO_WINDOW_RECT,s);
}
BOOL WINAPI MvdmSetConsoleCursorInfo(HANDLE h,const CONSOLE_CURSOR_INFO *p)
{
    if(ntvdm_console_handle_kind(h)!=2)return SetConsoleCursorInfo(h,p);
    return p?set_state(CONSOLE_IO_CURSOR_INFO,(State){.cursor_size=p->dwSize,.cursor_visible=p->bVisible!=0}):invalid_argument();
}
BOOL WINAPI MvdmGetConsoleCursorInfo(HANDLE h,CONSOLE_CURSOR_INFO *p)
{
    if(ntvdm_console_handle_kind(h)!=2)return GetConsoleCursorInfo(h,p);
    State s;
    if(!p)return invalid_argument();
    if(!operation(CONSOLE_IO_GET_CURSOR_INFO,(State){0},&s,NULL,0))return FALSE;
    p->dwSize=s.cursor_size;
    p->bVisible=(BOOL)s.cursor_visible;
    return TRUE;
}
BOOL WINAPI MvdmGetConsoleScreenBufferInfo(HANDLE h,CONSOLE_SCREEN_BUFFER_INFO *p)
{
    if(ntvdm_console_handle_kind(h)!=2)return GetConsoleScreenBufferInfo(h,p);
    State s;
    if(!p)return invalid_argument();
    if(!operation(CONSOLE_IO_SCREEN_INFO,(State){0},&s,NULL,0))return FALSE;
    *p=(CONSOLE_SCREEN_BUFFER_INFO){{(SHORT)s.width,(SHORT)s.height},{(SHORT)s.x,(SHORT)s.y},
        (WORD)s.attribute,box_of(&s),{(SHORT)s.max_width,(SHORT)s.max_height}};
    return TRUE;
}
BOOL WINAPI MvdmSetConsoleMode(HANDLE h,DWORD mode)
{
    DWORD kind=ntvdm_console_handle_kind(h);
    return kind?set_state(CONSOLE_IO_SET_MODE,(State){.mode=mode,.input=kind==1}):SetConsoleMode(h,mode);
}
BOOL WINAPI MvdmGetConsoleMode(HANDLE h,LPDWORD out)
{
    DWORD kind=ntvdm_console_handle_kind(h);
    if(!kind)return GetConsoleMode(h,out);
    if(!out)return invalid_argument();
    State s;
    if(!operation(CONSOLE_IO_GET_MODE,(State){.input=kind==1},&s,NULL,0))return FALSE;
    *out=s.mode;
    return TRUE;
}
BOOL WINAPI MvdmGetCurrentConsoleFont(HANDLE h,BOOL maxSize,CONSOLE_FONT_INFO *p)
{
    if(ntvdm_console_handle_kind(h)!=2)return GetCurrentConsoleFont(h,maxSize,p);
    if(!p)return invalid_argument();
    State s;
    if(!operation(CONSOLE_IO_CURRENT_FONT,(State){.mode=maxSize!=0},&s,NULL,0))return FALSE;
    p->nFont=s.count;
    p->dwFontSize=(COORD){(SHORT)s.x,(SHORT)s.y};
    return TRUE;
}
COORD WINAPI MvdmGetConsoleFontSize(HANDLE h,DWORD font)
{
    if(ntvdm_console_handle_kind(h)!=2)return GetConsoleFontSize(h,font);
    State s;
    return operation(CONSOLE_IO_FONT_SIZE,(State){.count=font},&s,NULL,0)?(COORD){(SHORT)s.x,(SHORT)s.y}:(COORD){0};
}
static UINT code_page(BOOL input)
{
    if(!compat_console_current())return input?GetConsoleCP():GetConsoleOutputCP();
    State s;
    return operation(CONSOLE_IO_CODE_PAGE,(State){.input=input},&s,NULL,0)?s.count:0;
}
UINT WINAPI MvdmGetConsoleCP(void){return code_page(TRUE);}
UINT WINAPI MvdmGetConsoleOutputCP(void){return code_page(FALSE);}
