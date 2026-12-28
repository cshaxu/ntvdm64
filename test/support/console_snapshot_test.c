#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
static unsigned geometry_calls,reads,scenario;
static char content(void)
{
    return (scenario==5 && reads>1) || (scenario==6 && !(reads&1)) ? 'B' : 'A';
}
static BOOL fake_info(HANDLE output,CONSOLE_SCREEN_BUFFER_INFO *info)
{
    (void)output;
    memset(info,0,sizeof(*info));
    info->dwSize.X=(scenario==1 && geometry_calls==0) ||
        (scenario==2 && !(geometry_calls&1)) ? 80 : 120;
    info->dwSize.Y=2;
    if(scenario==7)info->dwSize.X=0;
    if(scenario==8)info->dwSize.X=info->dwSize.Y=SHRT_MAX;
    info->srWindow.Right=info->dwSize.X-1;
    info->srWindow.Bottom=1;
    if(scenario==9){
        info->dwSize.Y=9001;
        info->srWindow.Top=77;info->srWindow.Bottom=78;
    }
    ++geometry_calls;return TRUE;
}
static BOOL fake_read(HANDLE output,LPSTR text,DWORD count,COORD start,LPDWORD read)
{
    (void)output;++reads;
    if(scenario==9 && (start.Y!=77 || count!=240))return FALSE;
    if(scenario==4){SetLastError(ERROR_ACCESS_DENIED);return FALSE;}
    memset(text,content(),count);*read=scenario==3 ? count-1 : count;return TRUE;
}
#define GetConsoleScreenBufferInfo fake_info
#define ReadConsoleOutputCharacterA fake_read
#include "console_snapshot.h"
#define CHECK(x) do{if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;}}while(0)
int main(void)
{
    for(scenario=0;scenario<7;++scenario) {
        CONSOLE_SCREEN_BUFFER_INFO info;char *text=NULL;DWORD count,error;
        geometry_calls=reads=0;
        error=observer_console_snapshot(NULL,&info,&text,&count);
        if(scenario<2 || scenario==5){
            CHECK(!error && text && count==240 && info.dwSize.X==120);
            CHECK(text[0]==(scenario==5 ? 'B' : 'A') && text[count-1]==text[0]);
            CHECK(reads==(scenario==0 ? 2u : 4u));free(text);
        }else{
            CHECK(!text && !count);
            CHECK(error==(DWORD)(scenario==4 ? ERROR_ACCESS_DENIED : ERROR_RETRY));
            CHECK(reads==(scenario==4 ? 1u : 8u));
        }
    }
    {
        const DWORD rejected[]={ERROR_INVALID_DATA,ERROR_NOT_SUPPORTED};
        for(scenario=7;scenario<9;++scenario) {
            CONSOLE_SCREEN_BUFFER_INFO info;
            char *text=NULL;
            DWORD count=1;
            reads=0;
            CHECK(observer_console_snapshot(NULL,&info,&text,&count)==rejected[scenario-7]);
            CHECK(!text && !count && !reads);
        }
    }
    {
        CONSOLE_SCREEN_BUFFER_INFO info;
        char *text=NULL;
        DWORD count;
        scenario=9;reads=0;
        CHECK(!observer_console_rows(NULL,TRUE,&info,&text,&count));
        CHECK(reads==2 && count==240 && info.dwSize.Y==9001 && info.srWindow.Top==77);
        free(text);
    }
    puts("PASS console snapshot: nine stable, retry, failed and invalid geometry cases plus scrolled viewport");
    return 0;
}
