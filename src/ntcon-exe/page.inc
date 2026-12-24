#include <stdlib.h>
#include "compat/include/console_io.h"

static COORD grid_extent(SMALL_RECT r){return (COORD){r.Right-r.Left+1,r.Bottom-r.Top+1};}
static SMALL_RECT grid_rect(COORD n){return (SMALL_RECT){0,0,n.X-1,n.Y-1};}
/* Win32 reports a clipped transfer as success. Private copies must be exact. */
static DWORD grid_cells(HANDLE h,SMALL_RECT box,CHAR_INFO *cells,COORD stride,BOOL write)
{
    SMALL_RECT actual=box;
    if(!(write?WriteConsoleOutputW(h,cells,stride,(COORD){0},&actual):
               ReadConsoleOutputW(h,cells,stride,(COORD){0},&actual)))return GetLastError();
    if(!memcmp(&box,&actual,sizeof box))return 0;
    return write?ERROR_WRITE_FAULT:ERROR_READ_FAULT;
}
static DWORD grid_copy(HANDLE src,SMALL_RECT from,HANDLE dst,SMALL_RECT to,WORD attr,BOOL extend)
{
    CHAR_INFO local[CONSOLE_IO_TILE_BYTES/sizeof(CHAR_INFO)];
    COORD n=grid_extent(to);
    int rows=max(1,(int)ARRAYSIZE(local)/n.X);
    CHAR_INFO *cells=rows==1 && n.X>(int)ARRAYSIZE(local)?malloc(n.X*sizeof *cells):local;
    if(!cells)return ERROR_OUTOFMEMORY;
    DWORD error=0;
    from.Right=min(from.Right,from.Left+n.X-1);
    int width=from.Right-from.Left+1;
    for(int y=0;y<n.Y && !error;y+=rows){
        COORD size={n.X,(SHORT)min(rows,n.Y-y)};
        int kept=max(0,min(size.Y,from.Bottom-from.Top-y+1));
        SMALL_RECT write={to.Left,(SHORT)(to.Top+y),to.Right,(SHORT)(to.Top+y+size.Y-1)};
        if(kept){
            SMALL_RECT read={from.Left,(SHORT)(from.Top+y),from.Right,(SHORT)(from.Top+y+kept-1)};
            error=grid_cells(src,read,cells,size,FALSE);
            if(error)break;
        }
        for(int row=width<n.X?0:kept;row<size.Y;row++){
            CHAR_INFO *line=cells+row*size.X;
            int used=row<kept?width:0;
            WORD fill=extend && used?line[used-1].Attributes:attr;
            for(int x=used;x<size.X;x++)line[x]=(CHAR_INFO){.Char.UnicodeChar=L' ',.Attributes=fill};
        }
        error=grid_cells(dst,write,cells,size,TRUE);
    }
    if(cells!=local)free(cells);
    return error;
}

/* Import a region directly into its final geometry. Blank pages receive a full frame. */
static DWORD grid_page(HANDLE src,const SMALL_RECT *region,COORD extent,BOOL blank,HANDLE *out)
{
    CONSOLE_SCREEN_BUFFER_INFO b,fresh;
    CONSOLE_CURSOR_INFO cursor;
    DWORD mode;
    if(!GetConsoleMode(src,&mode) || !GetConsoleCursorInfo(src,&cursor) ||
       !GetConsoleScreenBufferInfo(src,&b))return GetLastError();
    SMALL_RECT from=region?*region:grid_rect(b.dwSize);
    COORD n=extent.X || extent.Y?extent:grid_extent(from);
    COORD pos={b.dwCursorPosition.X-from.Left,b.dwCursorPosition.Y-from.Top};
    if(n.X<=0 || n.Y<=0)return ERROR_INVALID_PARAMETER;
    if((USHORT)pos.X>from.Right-from.Left || (USHORT)pos.Y>from.Bottom-from.Top)pos=(COORD){0};
    if(pos.X>=n.X)pos.X=0;
    if(pos.Y>=n.Y){from.Top+=pos.Y-n.Y+1;pos.Y=n.Y-1;}
    HANDLE h=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    if(h==INVALID_HANDLE_VALUE)return GetLastError();
    DWORD error=0;
    if(!GetConsoleScreenBufferInfo(h,&fresh))error=GetLastError();
    else{
        SMALL_RECT fit={0,0,min(fresh.srWindow.Right,n.X-1),min(fresh.srWindow.Bottom,n.Y-1)};
        if((memcmp(&fit,&fresh.srWindow,sizeof fit) && !SetConsoleWindowInfo(h,TRUE,&fit)) ||
           !SetConsoleScreenBufferSize(h,n) || !SetConsoleMode(h,mode) ||
           !SetConsoleCursorInfo(h,&cursor) || !SetConsoleCursorPosition(h,pos) ||
           !SetConsoleTextAttribute(h,b.wAttributes))error=GetLastError();
        else if(!blank)error=grid_copy(src,from,h,grid_rect(n),b.wAttributes,TRUE);
    }
    if(error)CloseHandle(h);
    else *out=h;
    return error;
}
