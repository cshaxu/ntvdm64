#ifndef OBSERVER_CONSOLE_SNAPSHOT_H
#define OBSERVER_CONSOLE_SNAPSHOT_H
#include <windows.h>
#include <stdlib.h>
#include <string.h>

/* Test observer only. A linear read must not be indexed with stale geometry.
 * Resize and repaint are separate operations: require repeated content too.
 * Retry bounded instability; report failure rather than inventing rows. */
static DWORD observer_console_rows(HANDLE output,BOOL visible,
    CONSOLE_SCREEN_BUFFER_INFO *info,char **screen,DWORD *count)
{
    unsigned attempt;
    *screen=NULL;*count=0;
    for(attempt=0;attempt<4;++attempt) {
        CONSOLE_SCREEN_BUFFER_INFO after;
        COORD origin={0,0};
        DWORD cells,read=0,verified=0,error;
        char *copy;
        if(!GetConsoleScreenBufferInfo(output,info))return GetLastError();
        if(info->dwSize.X<=0 || info->dwSize.Y<=0)return ERROR_INVALID_DATA;
        cells=(DWORD)info->dwSize.X*(DWORD)info->dwSize.Y;
        if(cells>4u*1024u*1024u)return ERROR_NOT_SUPPORTED;
        if(visible) {
            origin.Y=info->srWindow.Top;
            cells=(DWORD)info->dwSize.X*(info->srWindow.Bottom-origin.Y+1);
        }
        copy=(char*)malloc((size_t)cells*2);
        if(!copy)return ERROR_NOT_ENOUGH_MEMORY;
        if(!ReadConsoleOutputCharacterA(output,copy,cells,origin,&read) ||
           !ReadConsoleOutputCharacterA(output,copy+cells,cells,origin,&verified) ||
           !GetConsoleScreenBufferInfo(output,&after)) {
            error=GetLastError();free(copy);return error;
        }
        if(read==cells && verified==cells && !memcmp(copy,copy+cells,cells) &&
           info->dwSize.X==after.dwSize.X &&
           info->dwSize.Y==after.dwSize.Y &&
           !memcmp(&info->srWindow,&after.srWindow,sizeof(info->srWindow))) {
            *screen=copy;*count=read;return ERROR_SUCCESS;
        }
        free(copy);
    }
    return ERROR_RETRY;
}
static inline DWORD observer_console_snapshot(HANDLE output,
    CONSOLE_SCREEN_BUFFER_INFO *info,char **screen,DWORD *count)
{
    return observer_console_rows(output,FALSE,info,screen,count);
}
#endif
