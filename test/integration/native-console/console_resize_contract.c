/* Native regression for the NT4 row-preserving resize binding. */
#include <windows.h>
#include <stdio.h>
#include "ntcon-exe/page.inc"
static DWORD resize(HANDLE *page,COORD size,BOOL viewport)
{
    CONSOLE_SCREEN_BUFFER_INFO b;
    if(!GetConsoleScreenBufferInfo(*page,&b))return GetLastError();
    SMALL_RECT from=viewport?b.srWindow:ntcon_exe_grid_rect(b.dwSize);
    compat_console_io_state state={.x=b.dwCursorPosition.X,.y=b.dwCursorPosition.Y,.attribute=b.wAttributes};
    CHAR_INFO cells[80*25];
    if(size.X>80 || size.Y>25)return ERROR_INVALID_PARAMETER;
    DWORD error=ntcon_exe_snapshot_fit(*page,NULL,&state,from,size,cells);
    if(error)return error;
    SMALL_RECT tiny={0,0,0,0};
    if(!SetConsoleWindowInfo(*page,TRUE,&tiny) || !SetConsoleScreenBufferSize(*page,size) ||
       !SetConsoleCursorPosition(*page,(COORD){state.x,state.y}))error=GetLastError();
    else error=ntcon_exe_grid_cells(*page,ntcon_exe_grid_rect(size),cells,size,TRUE);
    return error;
}
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line=%d error=%lu\n",__LINE__,GetLastError()); return 1; } } while (0)
int main(int argc, char **argv)
{
    static const char witness[]="PASS row crop, grow, cursor clamp, invalid handle/size/window\n";
    HANDLE output, readonly;
    CONSOLE_SCREEN_BUFFER_INFO info;
    CHAR_INFO cells[80*25], readback[80*25];
    COORD size={80,25}, zero={0,0}, cursor={70,20};
    SMALL_RECT window={0,0,19,9}, rect={0,0,79,24};
    int x,y;
    if (argc>2) return 2;
    FreeConsole(); CHECK(AllocConsole()); ShowWindow(GetConsoleWindow(),SW_HIDE);
    output=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    CHECK(output!=INVALID_HANDLE_VALUE);
    CHECK(SetConsoleCursorPosition(output,zero));
    CHECK(SetConsoleWindowInfo(output,TRUE,&window));
    CHECK(SetConsoleScreenBufferSize(output,size));
    for(y=0;y<25;++y)for(x=0;x<80;++x) {
        cells[y*80+x].Char.UnicodeChar=(WCHAR)(L'A'+y);
        cells[y*80+x].Attributes=(WORD)(x==39?0x1e:7);
    }
    /* Exercise plain storage and an ordered fit followed by a viewport grow
     * against the same independent cursor, crop and colour expectations. */
    for(int pass=0;pass<2;++pass) {
        rect=(SMALL_RECT){0,0,79,24};
        CHECK(WriteConsoleOutputW(output,cells,size,zero,&rect));
        CHECK(SetConsoleCursorPosition(output,cursor));
        /* Establish the crop input after window setup. A modern Terminal can
         * resize its buffer when its viewport is changed; do not assume that
         * a second viewport change preserves this test's 80x25 source grid. */
        CHECK(GetConsoleScreenBufferInfo(output,&info));
        CHECK(info.dwSize.X==80 && info.dwSize.Y==25);
        CHECK(info.dwCursorPosition.X==70 && info.dwCursorPosition.Y==20);
        size.X=40; size.Y=12;
        if(pass)CHECK(SetConsoleWindowInfo(output,TRUE,&rect));
        CHECK(!resize(&output,size,pass));
        CHECK(GetConsoleScreenBufferInfo(output,&info));
        CHECK(info.dwCursorPosition.X==0 && info.dwCursorPosition.Y==11);
        rect.Left=rect.Top=0;rect.Right=39;rect.Bottom=11;
        CHECK(ReadConsoleOutputW(output,readback,size,zero,&rect));
        for(y=0;y<12;++y)for(x=0;x<40;++x)
            CHECK(readback[y*40+x].Char.UnicodeChar==(WCHAR)(L'A'+y+9));
        size.X=80;size.Y=25;
        CHECK(!resize(&output,size,FALSE));
        rect.Right=79;rect.Bottom=24;
        CHECK(ReadConsoleOutputW(output,readback,size,zero,&rect));
        for(y=0;y<25;++y)for(x=0;x<80;++x) {
            CHECK(readback[y*80+x].Char.UnicodeChar==(WCHAR)(y<12&&x<40?L'A'+y+9:L' '));
            CHECK(readback[y*80+x].Attributes==(y>=12?info.wAttributes:x>=39?0x1e:7));
        }
    }
    readonly=CreateFileW(L"CONOUT$",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_EXISTING,0,NULL);
    CHECK(readonly!=INVALID_HANDLE_VALUE);
    CHECK(ntcon_exe_grid_cells(readonly,(SMALL_RECT){0},cells,(COORD){1,1},TRUE)!=0);
    CloseHandle(readonly);
    CHECK(resize(&(HANDLE){INVALID_HANDLE_VALUE},size,FALSE)==ERROR_INVALID_HANDLE);
    size.X=0; CHECK(resize(&output,size,FALSE)==ERROR_INVALID_PARAMETER);
    rect.Left=10;rect.Right=5;
    CHECK(!SetConsoleWindowInfo(output,TRUE,&rect));
    CloseHandle(output);FreeConsole();
    if (argc==2) {
        FILE *report;
        CHECK(!fopen_s(&report,argv[1],"wb") && report);
        CHECK(fputs(witness,report)>=0);
        CHECK(!fclose(report));
    }
    fputs(witness,stderr);
    return 0;
}
