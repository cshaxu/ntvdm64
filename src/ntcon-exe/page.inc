#include <stdlib.h>
#include "compat/include/console_io.h"

static COORD grid_extent(SMALL_RECT r){return (COORD){r.Right-r.Left+1,r.Bottom-r.Top+1};}
static SMALL_RECT grid_rect(COORD n){return (SMALL_RECT){0,0,n.X-1,n.Y-1};}
static DWORD grid_cells(HANDLE h,SMALL_RECT box,CHAR_INFO *cells,COORD stride,BOOL write)
{
    SMALL_RECT actual=box;
    if(!(write?WriteConsoleOutputW(h,cells,stride,(COORD){0},&actual):
               ReadConsoleOutputW(h,cells,stride,(COORD){0},&actual)))return GetLastError();
    if(!memcmp(&box,&actual,sizeof box))return 0;
    return write?ERROR_WRITE_FAULT:ERROR_READ_FAULT;
}
/* Preserve rows, not reflow. Import from the borrowed root or a completed snapshot. */
static DWORD snapshot_copy(HANDLE root,const CHAR_INFO *source,int stride,SMALL_RECT from,
                           CHAR_INFO *dest,COORD n,WORD attr,BOOL extend)
{
    int w=min(n.X,from.Right-from.Left+1),h=min(n.Y,from.Bottom-from.Top+1);
    if(!source){
        from.Bottom=from.Top+h-1;from.Right=from.Left+w-1;
        DWORD error=grid_cells(root,from,dest,n,FALSE);
        if(error)return error;
    }
    for(int y=0;y<n.Y;y++,dest+=n.X){
        int used=y<h?w:0;
        if(source && used)memcpy(dest,source+(from.Top+y)*stride+from.Left,w*sizeof *dest);
        WORD fill=extend && used?dest[used-1].Attributes:attr;
        for(int x=used;x<n.X;x++)dest[x]=(CHAR_INFO){.Char.UnicodeChar=L' ',.Attributes=fill};
    }
    return 0;
}
static DWORD snapshot_fit(HANDLE root,CHAR_INFO **cells,console_io_state *b,SMALL_RECT from,COORD n)
{
    if(n.X<=0 || n.Y<=0)return ERROR_INVALID_PARAMETER;
    int x=b->x-from.Left,y=b->y-from.Top;
    if(x<0 || y<0 || x>from.Right-from.Left || y>from.Bottom-from.Top)x=y=0;
    if(x>=n.X)x=0;
    if(y>=n.Y){from.Top+=y-n.Y+1;y=n.Y-1;}
    CHAR_INFO *next=malloc((size_t)n.X*n.Y*sizeof *next);
    if(!next)return ERROR_OUTOFMEMORY;
    DWORD error=snapshot_copy(root,*cells,b->width,from,next,n,(WORD)b->attribute,TRUE);
    if(error){free(next);return error;}
    free(*cells);*cells=next;
    b->width=n.X;b->height=n.Y;b->x=x;b->y=y;
    b->left=b->top=0;b->right=n.X-1;b->bottom=n.Y-1;
    return 0;
}
