/* Compile the real importer; count host queries and inject only the negative
 * conversion result. No fixture renderer or production instrumentation. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
static unsigned queries,conversions;
static BOOL fail_conversion;
static BOOL constrain_clone;
static HANDLE test_create_buffer(DWORD access,DWORD sharing,
    const SECURITY_ATTRIBUTES *security,DWORD flags,LPVOID data)
{
    HANDLE buffer=CreateConsoleScreenBuffer(access,sharing,security,flags,data);
    if(constrain_clone && buffer!=INVALID_HANDLE_VALUE) {
        CONSOLE_SCREEN_BUFFER_INFO info;
        SMALL_RECT view;
        if(!GetConsoleScreenBufferInfo(buffer,&info))goto fail;
        view=(SMALL_RECT){0,0,min(53,min(info.dwSize.X,info.dwMaximumWindowSize.X))-1,
            min(14,min(info.dwSize.Y,info.dwMaximumWindowSize.Y))-1};
        if(!SetConsoleWindowInfo(buffer,TRUE,&view))goto fail;
    }
    return buffer;
fail:
    {DWORD error=GetLastError();CloseHandle(buffer);SetLastError(error);}
    return INVALID_HANDLE_VALUE;
}
static UINT counted_output_cp(void){++queries;return GetConsoleOutputCP();}
static int checked_conversion(UINT cp,DWORD flags,LPCCH text,int bytes,
    LPWSTR output,int count)
{
    ++conversions;
    if(fail_conversion){SetLastError(ERROR_NO_UNICODE_TRANSLATION);return 0;}
    return MultiByteToWideChar(cp,flags,text,bytes,output,count);
}
#define GetConsoleOutputCP counted_output_cp
#define MultiByteToWideChar checked_conversion
#define CreateConsoleScreenBuffer test_create_buffer
#include "../../../src/ntcon-exe/frontend_session.c"
#undef CreateConsoleScreenBuffer
#undef GetConsoleOutputCP
#undef MultiByteToWideChar
#define NTCON_TEST_INCLUDED_SESSION
#include "session_test.h"
static unsigned checks,failures;
static FILE *report;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(report,"FAIL %u %s error=%lu\n",__LINE__,#x,GetLastError());}}while(0)
int wmain(int argc,WCHAR **argv)
{
    frontend_session frontend={0};frontend_video video={0};
    HANDLE incoming=NULL;BYTE *payload=NULL;console_text_style *style;
    UINT saved;DWORD handles_before=0,handles_after=0;BOOL allocated=FALSE;
    unsigned pass,index;COORD size={80,28},origin={0,0};
    CHAR_INFO cells[80*50];CONSOLE_SCREEN_BUFFER_INFO info;
    CONSOLE_CURSOR_INFO cursor;SMALL_RECT rect;
    if(argc!=2 || _wfopen_s(&report,argv[1],L"wx"))return 2;
    saved=GetConsoleOutputCP();
    if(!saved){allocated=AllocConsole();CHECK(allocated);saved=GetConsoleOutputCP();}
    frontend.grid.page=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    CHECK(frontend.grid.page!=INVALID_HANDLE_VALUE);
    if(frontend.grid.page==INVALID_HANDLE_VALUE)goto done;

    payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*style)+80*50*3);
    CHECK(payload!=NULL);if(!payload)goto done;
    style=(console_text_style *)payload;style->font_height=16;
    style->cursor_height=4;style->cursor_visible=1;
    style->cursor_column=7;style->cursor_row=27;
    video.pixels=payload;video.description.kind=CONSOLE_VIDEO_TEXT_FRAME;
    video.description.width=80;video.description.height=28;
    for(pass=0;pass<3;++pass){
        UINT cp=pass ? 850 : 437;unsigned step=pass ? 3 : 2;
        WCHAR expected=0;char glyph=-101; /* byte 0x9b, without narrowing */
        CHECK(SetConsoleOutputCP(cp));
        CHECK(MultiByteToWideChar(cp,0,&glyph,1,&expected,1)==1);
        video.description.stride=80*step;
        for(index=0;index<80*28;++index){
            BYTE *cell=payload+sizeof(*style)+index*step;
            cell[0]=0x9b;cell[1]=0x1e;if(step==3)cell[2]=CONSOLE_TEXT_UNDERLINE;
        }
        queries=conversions=0;
        CHECK(grid_stage(&frontend,&video.description,payload)==0);
        CHECK(queries==1 && conversions==(pass==2?0:256));
        CHECK((incoming=frontend.grid.candidate)!=NULL);frontend.grid.candidate=NULL;
        if(!incoming)break;
        rect=(SMALL_RECT){0,0,79,27};
        CHECK(ReadConsoleOutputW(incoming,cells,size,origin,&rect));
        for(index=0;index<80*28;++index){
            CHECK(cells[index].Char.UnicodeChar==expected);
            CHECK(cells[index].Attributes==(WORD)(0x1e|(step==3 ? COMMON_LVB_UNDERSCORE : 0)));
        }
        CHECK(GetConsoleScreenBufferInfo(incoming,&info));
        CHECK(info.dwSize.X==80 && info.dwSize.Y==28 &&
            info.dwCursorPosition.X==7 && info.dwCursorPosition.Y==27);
        CHECK(GetConsoleCursorInfo(incoming,&cursor));
        CHECK(cursor.bVisible && cursor.dwSize==25);
        CloseHandle(incoming);incoming=NULL;
    }
    /* Complete tall frames survive a smaller physical viewport. Repeated
     * imports clone a tall source too; shrinking must keep the viewport legal.
     * No glyph, final row, attribute or buffer-relative cursor is truncated. */
    for(pass=0;pass<4;++pass) {
        unsigned rows=pass==2 ? 25 : 50;
        video.description.height=rows;video.description.stride=80*2;
        style->cursor_row=rows-1;style->cursor_column=79;
        for(index=0;index<80*rows;++index) {
            payload[sizeof(*style)+index*2]=(BYTE)('A'+index/80%26);
            payload[sizeof(*style)+index*2+1]=0x2f;
        }
        CHECK(grid_stage(&frontend,&video.description,payload)==0);
        CHECK((incoming=frontend.grid.candidate)!=NULL);frontend.grid.candidate=NULL;if(!incoming)break;
        CHECK(GetConsoleScreenBufferInfo(incoming,&info));
        CHECK(info.dwSize.X==80 && info.dwSize.Y==(SHORT)rows);
        CHECK(info.srWindow.Right-info.srWindow.Left+1<=info.dwMaximumWindowSize.X &&
            info.srWindow.Bottom-info.srWindow.Top+1<=info.dwMaximumWindowSize.Y);
        CHECK(info.dwCursorPosition.X==79 && info.dwCursorPosition.Y==(SHORT)rows-1);
        rect=(SMALL_RECT){0,0,79,(SHORT)rows-1};size.Y=(SHORT)rows;
        CHECK(ReadConsoleOutputW(incoming,cells,size,origin,&rect));
        for(index=0;index<80*rows;++index) {
            CHECK(cells[index].Char.UnicodeChar==(WCHAR)('A'+index/80%26));
            CHECK(cells[index].Attributes==0x2f);
        }
        CloseHandle(frontend.grid.page);frontend.grid.page=incoming;incoming=NULL;
    }
    /* Conversion failure must release its candidate, not replace the source. */
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles_before));
    CHECK(SetConsoleOutputCP(437));fail_conversion=TRUE;queries=conversions=0;
    CHECK(grid_stage(&frontend,&video.description,payload)==ERROR_NO_UNICODE_TRANSLATION);
    fail_conversion=FALSE;
    CHECK(!incoming && queries==1 && conversions==1);
    CHECK(GetConsoleScreenBufferInfo(frontend.grid.page,&info));
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles_after));
    CHECK(handles_before==handles_after);
    /* Reacquisition clones storage. Constrain the newly created clone too:
     * a new Console buffer inherits the active buffer's viewport, not its
     * source's viewport. Verify no enlargement of that actual input. */
    CloseHandle(frontend.grid.page);
    frontend.grid.page=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    frontend.original=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    CHECK(frontend.grid.page!=INVALID_HANDLE_VALUE && frontend.original!=INVALID_HANDLE_VALUE);
    if(frontend.grid.page!=INVALID_HANDLE_VALUE && frontend.original!=INVALID_HANDLE_VALUE) {
        HANDLE surfaces[2]={frontend.grid.page,frontend.original};
        SHORT native_width=0,native_height=0;
        for(index=0;index<2;++index) {
            CHECK(SetConsoleWindowInfo(surfaces[index],TRUE,&(SMALL_RECT){0,0,0,0}));
            CHECK(SetConsoleScreenBufferSize(surfaces[index],(COORD){80,22}));
            CHECK(GetConsoleScreenBufferInfo(surfaces[index],&info));
            native_width=min(53,info.dwMaximumWindowSize.X);
            native_height=min(14,info.dwMaximumWindowSize.Y);
            CHECK(SetConsoleWindowInfo(surfaces[index],TRUE,&(SMALL_RECT){0,0,native_width-1,native_height-1}));
        }
        frontend.grid.view=(SMALL_RECT){0,0,79,21};
        CHECK(SetConsoleCursorPosition(frontend.grid.page,(COORD){7,21}));
        for(index=0;index<80*22;++index){cells[index].Char.UnicodeChar=L'Z';cells[index].Attributes=0x1f;}
        rect=(SMALL_RECT){0,0,79,21};
        CHECK(WriteConsoleOutputW(frontend.grid.page,cells,(COORD){80,22},origin,&rect));
        constrain_clone=TRUE;
        for(pass=0;pass<2;++pass) {
            CHECK(!grid_page(frontend.grid.page,&frontend.grid.view,(COORD){0},&frontend.grid.candidate));
            frontend.grid.pending=frontend.grid.view;grid_swap(&frontend);
            CHECK(GetConsoleScreenBufferInfo(frontend.grid.page,&info));
            CHECK(info.dwSize.X==80 && info.dwSize.Y==22 &&
                info.dwCursorPosition.X==7 && info.dwCursorPosition.Y==21);
            CHECK(info.srWindow.Right-info.srWindow.Left+1<=native_width &&
                info.srWindow.Bottom-info.srWindow.Top+1<=native_height);
            rect=(SMALL_RECT){0,0,79,21};
            CHECK(ReadConsoleOutputW(frontend.grid.page,cells,(COORD){80,22},origin,&rect));
            for(index=0;index<80*22;++index)CHECK(cells[index].Char.UnicodeChar==L'Z' && cells[index].Attributes==0x1f);
        }
        constrain_clone=FALSE;
    }
done:
    if(frontend.original && frontend.original!=INVALID_HANDLE_VALUE)CloseHandle(frontend.original);
    if(incoming)CloseHandle(incoming);
    if(payload)HeapFree(GetProcessHeap(),0,payload);
    if(frontend.grid.page && frontend.grid.page!=INVALID_HANDLE_VALUE)
        CloseHandle(frontend.grid.page);
    if(saved)CHECK(SetConsoleOutputCP(saved));
    if(allocated)FreeConsole();
    fprintf(report,"FRAME-CODEPAGE checks=%u failures=%u production-import=yes repeated-frame=yes\n",checks,failures);
    fclose(report);return failures ? 1 : 0;
}
