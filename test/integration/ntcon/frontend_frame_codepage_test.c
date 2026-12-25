/* Compile the real importer; count host queries and inject only the negative
 * conversion result. No fixture renderer or production instrumentation. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
static unsigned queries,conversions;
static BOOL fail_conversion;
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
#include "../../../src/ntcon-exe/frontend_session.c"
#undef GetConsoleOutputCP
#undef MultiByteToWideChar
#define NTCON_EXE_TEST_INCLUDED_SESSION
#include "../../ntcon-exe/session_fixture.h"
static unsigned checks,failures;
static FILE *report;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(report,"FAIL %u %s error=%lu\n",__LINE__,#x,GetLastError());}}while(0)
int wmain(int argc,WCHAR **argv)
{
    ntcon_exe_frontend_session frontend={0};compat_console_frontend_video video={0};
    CHAR_INFO *incoming=NULL;BYTE *payload=NULL;compat_console_text_style *style;
    UINT saved;DWORD handles_before=0,handles_after=0;BOOL allocated=FALSE;
    unsigned pass,index;COORD size={80,28},origin={0,0};
    CHAR_INFO cells[80*50];CONSOLE_SCREEN_BUFFER_INFO info;
    SMALL_RECT rect;
    if(argc!=2 || _wfopen_s(&report,argv[1],L"wx"))return 2;
    saved=GetConsoleOutputCP();
    if(!saved){allocated=AllocConsole();CHECK(allocated);saved=GetConsoleOutputCP();}
    frontend.input_handle=CreateFileW(L"CONIN$",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    CHECK(frontend.input_handle!=INVALID_HANDLE_VALUE);
    if(frontend.input_handle==INVALID_HANDLE_VALUE)goto done;
    frontend.original=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    CHECK(frontend.original!=INVALID_HANDLE_VALUE);
    if(frontend.original==INVALID_HANDLE_VALUE)goto done;

    CHECK(!ntcon_exe_grid_init(&frontend,frontend.original));
    payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*style)+80*50*3);
    CHECK(payload!=NULL);if(!payload)goto done;
    style=(compat_console_text_style *)payload;style->font_height=16;
    style->cursor_height=4;style->cursor_visible=1;
    style->cursor_column=7;style->cursor_row=27;
    video.pixels=payload;video.description.kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME;
    video.description.width=80;video.description.height=28;
    for(pass=0;pass<3;++pass){
        UINT cp=pass ? 850 : 437;unsigned step=pass ? 3 : 2;
        WCHAR expected=0;char glyph=-101; /* byte 0x9b, without narrowing */
        CHECK(SetConsoleOutputCP(cp));
        CHECK(MultiByteToWideChar(cp,0,&glyph,1,&expected,1)==1);
        video.description.stride=80*step;
        for(index=0;index<80*28;++index){
            BYTE *cell=payload+sizeof(*style)+index*step;
            cell[0]=0x9b;cell[1]=0x1e;if(step==3)cell[2]=COMPAT_CONSOLE_TEXT_UNDERLINE;
        }
        queries=conversions=0;
        CHECK(ntcon_exe_grid_stage(&frontend,&video.description,payload)==0);
        CHECK(queries==1 && conversions==(pass==2?0:256));
        CHECK(!frontend.video.pending && frontend.grid.deferred);
        frontend.video=video;
        CHECK(!ntcon_exe_grid_materialize(&frontend));
        CHECK((incoming=frontend.grid.cells)!=NULL);
        if(!incoming)break;
        memcpy(cells,incoming,80*28*sizeof *cells);
        for(index=0;index<80*28;++index){
            CHECK(cells[index].Char.UnicodeChar==expected);
            CHECK(cells[index].Attributes==(WORD)(0x1e|(step==3 ? COMMON_LVB_UNDERSCORE : 0)));
        }
        CHECK(frontend.grid.state.width==80 && frontend.grid.state.height==28 &&
            frontend.grid.state.x==7 && frontend.grid.state.y==27);
        CHECK(frontend.grid.state.cursor_visible && frontend.grid.state.cursor_size==25);
        incoming=NULL;
    }
    /* Complete tall frames survive a smaller physical viewport. Repeated
     * imports must preserve the full page through mode changes.
     * No glyph, final row, attribute or buffer-relative cursor is truncated. */
    for(pass=0;pass<4;++pass) {
        unsigned rows=pass==2 ? 25 : 50;
        video.description.height=rows;video.description.stride=80*2;
        style->cursor_row=rows-1;style->cursor_column=79;
        for(index=0;index<80*rows;++index) {
            payload[sizeof(*style)+index*2]=(BYTE)('A'+index/80%26);
            payload[sizeof(*style)+index*2+1]=0x2f;
        }
        CHECK(ntcon_exe_grid_stage(&frontend,&video.description,payload)==0);
        CHECK(!frontend.video.pending && frontend.grid.deferred);
        frontend.video=video;
        CHECK(!ntcon_exe_grid_materialize(&frontend));
        CHECK((incoming=frontend.grid.cells)!=NULL);if(!incoming)break;
        CHECK(frontend.grid.state.width==80 && frontend.grid.state.height==(SHORT)rows);
        CHECK(frontend.grid.state.x==79 && frontend.grid.state.y==(SHORT)rows-1);
        memcpy(cells,incoming,80*rows*sizeof *cells);
        for(index=0;index<80*rows;++index) {
            CHECK(cells[index].Char.UnicodeChar==(WCHAR)('A'+index/80%26));
            CHECK(cells[index].Attributes==0x2f);
        }
        incoming=NULL;
    }
    /* Conversion failure must leave the committed source intact. */
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles_before));
    incoming=frontend.grid.cells;
    CHECK(SetConsoleOutputCP(437));fail_conversion=TRUE;queries=conversions=0;
    CHECK(ntcon_exe_grid_stage(&frontend,&video.description,payload)==ERROR_NO_UNICODE_TRANSLATION);
    fail_conversion=FALSE;
    CHECK(incoming==frontend.grid.cells && queries==1 && conversions==1);
    CHECK(!memcmp(incoming,cells,sizeof cells));
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles_after));
    CHECK(handles_before==handles_after);
    /* The root has a small physical viewport. Repeated handoffs must neither
       resize it nor truncate the committed frame or cursor. */
    HANDLE root=frontend.original;
    CHECK(SetConsoleWindowInfo(root,TRUE,&(SMALL_RECT){0,0,0,0}));
    CHECK(SetConsoleScreenBufferSize(root,(COORD){80,22}));
    CHECK(GetConsoleScreenBufferInfo(root,&info));
    SHORT width=min(53,info.dwMaximumWindowSize.X),height=min(14,info.dwMaximumWindowSize.Y);
    CHECK(SetConsoleWindowInfo(root,TRUE,&(SMALL_RECT){0,0,width-1,height-1}));
    video.description.height=22;style->cursor_row=21;style->cursor_column=7;
    for(index=0;index<80*22;++index){
        payload[sizeof(*style)+2*index]='Z';payload[sizeof(*style)+2*index+1]=0x1f;
    }
    for(pass=0;pass<2;++pass){
        ntcon_exe_grid_dispose(&frontend);
        CHECK(!ntcon_exe_grid_init(&frontend,root) && !frontend.grid.cells);
        CHECK(!ntcon_exe_grid_stage(&frontend,&video.description,payload));
        frontend.video=video;
        CHECK(!ntcon_exe_grid_restore(&frontend,root));
        CHECK(GetConsoleScreenBufferInfo(root,&info));
        CHECK(info.dwSize.X==80 && info.dwSize.Y==22 &&
            info.dwCursorPosition.X==7 && info.dwCursorPosition.Y==21);
        CHECK(info.srWindow.Right-info.srWindow.Left+1==width &&
            info.srWindow.Bottom-info.srWindow.Top+1==height);
        rect=(SMALL_RECT){0,0,79,21};size.Y=22;
        CHECK(ReadConsoleOutputW(root,cells,size,origin,&rect));
        for(index=0;index<80*22;++index)CHECK(cells[index].Char.UnicodeChar==L'Z' && cells[index].Attributes==0x1f);
    }
done:
    if(frontend.input_handle!=INVALID_HANDLE_VALUE)CloseHandle(frontend.input_handle);
    if(frontend.original && frontend.original!=INVALID_HANDLE_VALUE)CloseHandle(frontend.original);
    if(payload)HeapFree(GetProcessHeap(),0,payload);
    ntcon_exe_grid_dispose(&frontend);
    if(saved)CHECK(SetConsoleOutputCP(saved));
    if(allocated)FreeConsole();
    fprintf(report,"FRAME-CODEPAGE checks=%u failures=%u production-import=yes repeated-frame=yes\n",checks,failures);
    fclose(report);return failures ? 1 : 0;
}
