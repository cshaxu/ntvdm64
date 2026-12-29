/* Real Console is the conversion oracle; no test VT parser or quantizer.
 * Producer builds at either width; verifier links actual capture/presentation. */
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static const char *sequences[]={
    "\x1b[31;44mA\x1b[92;105mB\x1b[0mC",
    "\x1b[38;5;196;48;5;21mA\x1b[38;5;123;48;5;234mB\x1b[0mC",
    "\x1b[38;2;123;45;67;48;2;23;145;210mA\x1b[38;2;10;200;90;48;2;190;30;160mB\x1b[0mC",
    "\x1b[31;44mA\x1b[39;49mB\x1b[0mC"
};
static int emit(int index,int split)
{
    const char *s=sequences[index];DWORD n,w;
    HANDLE out=GetStdHandle(STD_OUTPUT_HANDLE);
    if(GetFileType(out)!=FILE_TYPE_CHAR && GetStdHandle(STD_ERROR_HANDLE)!=out)return 11;
    while(*s){n=split?1:(DWORD)strlen(s);if(!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),s,n,&w,NULL)||w!=n)return 10;s+=n;}
    return 0;
}
/* One Console writer per architecture. The observer checks the complete
 * frame following every command, including each fragmented write. */
static int emit_batch(const char *name)
{
    HANDLE ready=OpenEventA(EVENT_MODIFY_STATE,FALSE,name);
    BYTE request;DWORD n;
    if(!ready)return 12;
    while(ReadFile(GetStdHandle(STD_INPUT_HANDLE),&request,1,&n,NULL)){
        if(n!=1 || request>=8 || emit(request/2,request%2) || !SetEvent(ready))return 13;
    }
    DWORD error=GetLastError();
    CloseHandle(ready);
    return error==ERROR_BROKEN_PIPE?0:14;
}
#ifndef VT_PRODUCER_ONLY
#include "ntvwm-exe/console_state.h"
#include "ntvwm-exe/native_text.h"
#include "../../ntcon-exe/session_fixture.h"
#include "lib/window/win32/presentation.h"
#include "kvm/window/render.h"
#include "ntvwm-exe/native_process.h"
static FILE *logfile;
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(logfile,"FAIL line=%d error=%lu %s\n",__LINE__,GetLastError(),#x);}}while(0)
static DWORD rgb(COLORREF c){return ((DWORD)GetRValue(c)<<16)|((DWORD)GetGValue(c)<<8)|GetBValue(c);}
static HANDLE start_producer(const char *exe,HANDLE out,HANDLE input,const char *batch)
{
    PROCESS_INFORMATION pi={0};WCHAR application[1024],cmd[2048],directory[32768];
    DWORD error;VDM_NATIVE view;common_codec_run16_native_start start={0};
    if(!MultiByteToWideChar(CP_ACP,MB_ERR_INVALID_CHARS,exe,-1,application,1024))return NULL;
    if(!GetCurrentDirectoryW(32768,directory))return NULL;
    if(batch)swprintf_s(cmd,2048,L"\"%ls\" --batch %hs",application,batch);
    else swprintf_s(cmd,2048,L"\"%ls\" --emit 2 1",application);
    start.application=application;start.command=cmd;start.directory=directory;
    start.environment=GetEnvironmentStringsW();if(!start.environment)return NULL;
    start.standard[0]=input;start.standard[1]=start.standard[2]=out;
    error=common_codec_native_launch_view(&view,&start);
    if(!error)error=ntvwm_exe_native_launch_start_suspended(&view,GetCurrentProcess(),NULL,NULL,&pi);
    if(!error && ResumeThread(pi.hThread)==(DWORD)-1) {
        error=GetLastError();
        TerminateProcess(pi.hProcess,error);
        CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
    }
    FreeEnvironmentStringsW((LPWCH)start.environment);
    if(error){SetLastError(error);return NULL;}
    CloseHandle(pi.hThread);
    return pi.hProcess;
}
static BOOL finish_producer(HANDLE child)
{
    DWORD result=999;
    if(!child)return FALSE;
    if(WaitForSingleObject(child,10000)!=WAIT_OBJECT_0){TerminateProcess(child,1460);WaitForSingleObject(child,5000);}
    GetExitCodeProcess(child,&result);CloseHandle(child);
    return result==0;
}
static void inspect(ntcon_exe_frontend_session *frontend,HANDLE source,HANDLE visible,
    const char *name,WORD *attributes)
{
    ntvwm_exe_capture capture={0};CHAR_INFO cells[2000],oracle[2000],shown[2000];
    CONSOLE_SCREEN_BUFFER_INFOEX info={sizeof(info)},projected={sizeof(projected)};
    compat_console_text_style font={0};compat_console_video_description description;
    kvm_types_window_frame_storage *frame=calloc(1,sizeof(*frame));BYTE *payload=NULL;
    DWORD error,count=0,offset=0;SMALL_RECT region;COORD size={80,25},zero={0,0};
    unsigned i,x,y;lib_u32 width,height,*pixels=NULL;lib_bool valid=0;lib_window_rect changed;
    lib_window raster={0};
    CHECK(frame!=NULL);if(!frame)return;
    CHECK(GetConsoleScreenBufferInfoEx(source,&info));
    region=(SMALL_RECT){0,0,79,24};CHECK(ReadConsoleOutputW(source,oracle,size,zero,&region));
    HANDLE owned;
    error=DuplicateHandle(GetCurrentProcess(),source,GetCurrentProcess(),&owned,0,FALSE,DUPLICATE_SAME_ACCESS)
        ? ntvwm_exe_capture_adopt(&capture,owned) : GetLastError();
    CHECK(error==0);if(error)goto done;
    while(offset<2000){error=ntvwm_exe_capture_read(&capture,offset,cells+offset,2000-offset,&count);
        CHECK(error==0 && count>0);if(error||!count)goto done;offset+=count;}
    CHECK(!memcmp(cells,oracle,sizeof(cells)));
    CHECK(!memcmp(capture.info.ColorTable,info.ColorTable,sizeof(info.ColorTable)));
    /* Deliberate two-colour glyph gives independent foreground/background
     * pixel witnesses, without relying on a host font or screenshots. */
    font.font_height=16;for(i=0;i<256;++i)memset(font.fonts[0][i],0x80,16);
    capture.cursor.bVisible=FALSE;
    error=ntvwm_exe_text_frame_pack(&capture.info,&capture.cursor,cells,2000,&font,&description,&payload);
    CHECK(error==0);if(error)goto done;
    DWORD id=frontend->video.serial+1;
    error=ntcon_exe_test_publish(frontend,id,&description,payload);
    CHECK(!error);if(error)goto done;
    CHECK(ntcon_exe_test_drain(frontend)==0);
    error=kvm_base_publisher_copy_published_frame(&frontend->publisher,1,frame)?0:ERROR_INVALID_DATA;
    CHECK(!error);if(error)goto done;
    CHECK(kvm_window_frame_size(&frame->frame,&width,&height));
    pixels=calloc((size_t)width*height,sizeof(*pixels));CHECK(pixels!=NULL);if(!pixels)goto done;
    CHECK(kvm_window_render_frame(&frame->frame,pixels,width,height,&valid,&raster,&changed));
    /* A live Unicode frame uses the inherited font without mutating a Console page. */
    struct { compat_console_native_frame frame; CHAR_INFO cells[2000]; } live={
        .frame={.rows={0x1ffffff},.state={.width=80,.height=25,.pointer_x=-1,.pointer_y=-1,
            .right=79,.bottom=24,.attribute=info.wAttributes,.cursor_size=capture.cursor.dwSize,
            .x=info.dwCursorPosition.X,.y=info.dwCursorPosition.Y}}};
    memcpy(live.cells,cells,sizeof(cells));
    description.kind=COMPAT_CONSOLE_VIDEO_NATIVE;description.bytes=sizeof live;
    description.depth=32;description.stride=80*sizeof(CHAR_INFO);
    CHECK(!ntcon_exe_test_publish(frontend,id+1,&description,&live));
    compat_console_io_reply r={.data=(BYTE *)shown};
    compat_console_io_request barrier={.operation=COMPAT_CONSOLE_IO_PRESENT_BARRIER,.state.mode=id+1};
    CHECK(!ntcon_exe_test_send(frontend,&barrier,&r));
    CHECK(GetConsoleScreenBufferInfoEx(visible,&projected));
    region=(SMALL_RECT){0,0,79,24};
    CHECK(ReadConsoleOutputW(visible,shown,size,zero,&region));
    CHECK(!memcmp(projected.ColorTable,info.ColorTable,sizeof(info.ColorTable)));
    for(i=0;i<16;++i)CHECK(description.palette[i]==rgb(info.ColorTable[i]) && frame->data.text->text_palette[i]==rgb(info.ColorTable[i]));
    for(y=0;y<25;++y)for(x=0;x<80;++x){
        WORD a=cells[y*80+x].Attributes&255;const kvm_types_text_cell *c=&frame->data.text->cells[y*frame->data.text->stride+x];
        CHECK((shown[y*80+x].Attributes&255)==a);
        CHECK((kvm_base_text_attribute(*c)&255)==a);
        CHECK(pixels[(y*16)*width+x*8]==rgb(info.ColorTable[a&15]));
        CHECK(pixels[(y*16)*width+x*8+1]==rgb(info.ColorTable[a>>4]));
        if(cells[y*80+x].Char.UnicodeChar>=32 && cells[y*80+x].Char.UnicodeChar<127)
            CHECK(shown[y*80+x].Char.UnicodeChar==cells[y*80+x].Char.UnicodeChar);
    }
    /* Sample the post-handoff publication independently. Matching glyphs
       must still use the inherited VGA bank after a Unicode-only commit. */
    if(!kvm_base_publisher_copy_published_frame(&frontend->publisher,1,frame) ||
       !frame->frame.text || frame->frame.text->text_columns!=80 || frame->frame.text->text_rows!=25 ||
       frame->frame.text->font_height!=16){CHECK(FALSE);goto done;}
    valid=0;
    memset(pixels,0,width*height*sizeof(*pixels));
    CHECK(kvm_window_render_frame(&frame->frame,pixels,width,height,&valid,&raster,&changed));
    for(i=0;i<2000;++i){
        WCHAR ch=cells[i].Char.UnicodeChar;
        WORD a=cells[i].Attributes&255;
        if(ch<32 || ch>=127)continue;
        unsigned index=(i/80)*16*width+(i%80)*8;
        CHECK(pixels[index]==rgb(info.ColorTable[a&15]) && pixels[index+1]==rgb(info.ColorTable[a>>4]));
    }
    fprintf(logfile,"CASE %s",name);
    for(i=0;i<3;++i){WORD a=cells[i].Attributes&255;attributes[i]=a;
        fprintf(logfile," cell%u=U+%04x/attr%02x/fg%06lx/bg%06lx",i,cells[i].Char.UnicodeChar,a,rgb(info.ColorTable[a&15]),rgb(info.ColorTable[a>>4]));}
    fprintf(logfile," capture=production console=production window=production-pixels\n");
done:
    CHECK(!lib_window_win32_destroy_surface(&raster.masks));
    ntvwm_exe_capture_end(&capture);
    if(payload)HeapFree(GetProcessHeap(),0,payload);free(pixels);kvm_base_window_frame_release(frame);free(frame);
}
static void raw_outputs(const char *exe,const char *prefix)
{
    char path[2048],actual[256]={0};HANDLE file,read_pipe,write_pipe;DWORD count,mode;
    sprintf_s(path,sizeof(path),"%s.raw",prefix);
    file=CreateFileA(path,GENERIC_READ|GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);if(file==INVALID_HANDLE_VALUE)return;
    CHECK(!GetConsoleMode(file,&mode));CHECK(finish_producer(start_producer(exe,file,GetStdHandle(STD_INPUT_HANDLE),NULL)));
    CHECK(SetFilePointer(file,0,NULL,FILE_BEGIN)!=INVALID_SET_FILE_POINTER);
    CHECK(ReadFile(file,actual,sizeof(actual),&count,NULL));
    CHECK(count==strlen(sequences[2]) && !memcmp(actual,sequences[2],count));CloseHandle(file);
    if(!CreatePipe(&read_pipe,&write_pipe,NULL,0)){CHECK(FALSE);return;}
    CHECK(!GetConsoleMode(write_pipe,&mode));CHECK(finish_producer(start_producer(exe,write_pipe,GetStdHandle(STD_INPUT_HANDLE),NULL)));CloseHandle(write_pipe);
    CHECK(ReadFile(read_pipe,actual,sizeof(actual),&count,NULL));
    CHECK(count==strlen(sequences[2]) && !memcmp(actual,sequences[2],count));CloseHandle(read_pipe);
}
static int verify(const char *report,const char *writer)
{
    ntcon_exe_frontend_session *frontend=NULL;HANDLE input=NULL,visible=NULL,original=NULL,source=INVALID_HANDLE_VALUE;
    CONSOLE_SCREEN_BUFFER_INFOEX palette={sizeof(palette)},initial={sizeof(initial)},restored={sizeof(restored)};
    DWORD count;WORD complete[4][3]={{0}},attrs[3]={0};int index,split,pass;char name[80];
    HANDLE request=NULL,reader=NULL,waits[2]={0};
    char event_name[64];
    checks=failures=0;
    if(fopen_s(&logfile,report,"wx"))return 2;
    CHECK(ntcon_exe_frontend_session_create(&frontend)==0);if(!frontend)goto done;
    CHECK(ntcon_exe_test_session_console(frontend,&input,&original)==0);if(input)CloseHandle(input);
    CHECK(GetConsoleScreenBufferInfoEx(original,&initial));
    CHECK(!ntcon_exe_test_attach(frontend));
    CHECK(ntcon_exe_test_session_console(frontend,&input,&visible)==0);if(input)CloseHandle(input);
    source=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    CHECK(source!=INVALID_HANDLE_VALUE);if(source==INVALID_HANDLE_VALUE)goto done;
    {SMALL_RECT tiny={0,0,0,0},view={0,0,79,24};
        CHECK(SetConsoleWindowInfo(source,TRUE,&tiny));CHECK(SetConsoleScreenBufferSize(source,(COORD){80,25}));
        CHECK(SetConsoleWindowInfo(source,TRUE,&view));}
    CHECK(GetConsoleScreenBufferInfoEx(source,&palette));
    sprintf_s(event_name,sizeof(event_name),"Local\\vt-writer-%lu",GetCurrentProcessId());
    waits[0]=CreateEventA(NULL,FALSE,FALSE,event_name);
    if(!waits[0] || !CreatePipe(&reader,&request,NULL,0)){CHECK(FALSE);goto done;}
    waits[1]=start_producer(writer,source,reader,event_name);
    CloseHandle(reader);
    if(!waits[1]){CHECK(FALSE);goto done;}
    for(pass=0;pass<2;++pass){
        if(pass){for(index=0;index<16;++index)palette.ColorTable[index]=RGB(index*13+5,index*7+11,index*11+3);
            ++palette.srWindow.Right;++palette.srWindow.Bottom;CHECK(SetConsoleScreenBufferInfoEx(source,&palette));
            inspect(frontend,source,visible,"palette-only-retained-api-cells",attrs);}
        for(index=0;index<5;++index)for(split=0;split<2;++split){
            BOOL vt=index!=4;
            CHECK(SetConsoleMode(source,ENABLE_PROCESSED_OUTPUT|ENABLE_WRAP_AT_EOL_OUTPUT|(vt?ENABLE_VIRTUAL_TERMINAL_PROCESSING:0)));
            CHECK(FillConsoleOutputCharacterW(source,L' ',2000,(COORD){0,0},&count)&&count==2000);
            CHECK(FillConsoleOutputAttribute(source,7,2000,(COORD){0,0},&count)&&count==2000);
            CHECK(SetConsoleTextAttribute(source,7));CHECK(SetConsoleCursorPosition(source,(COORD){0,0}));
            BYTE command=(BYTE)((index%4)*2+split);
            BOOL emitted=WriteFile(request,&command,1,&count,NULL) && count==1 &&
                WaitForMultipleObjects(2,waits,FALSE,10000)==WAIT_OBJECT_0;
            CHECK(emitted);if(!emitted)goto done;
            if(!vt){CHAR_INFO literal[3];SMALL_RECT area={0,0,2,0};
                CHECK(ReadConsoleOutputW(source,literal,(COORD){3,1},(COORD){0,0},&area));
                CHECK(literal[1].Char.UnicodeChar==L'[' && literal[2].Char.UnicodeChar==L'3' && literal[1].Attributes==7);}
            sprintf_s(name,sizeof(name),"palette=%d sequence=%d vt=%d split=%d",pass,index,vt,split);
            inspect(frontend,source,visible,name,attrs);
            if(index<4){if(!split)memcpy(complete[index],attrs,sizeof(attrs));else CHECK(!memcmp(complete[index],attrs,sizeof(attrs)));}
            if(index==0){CHECK(attrs[0]==0x14);CHECK(attrs[1]==0xda);CHECK(attrs[2]==7);}
        }
        /* Explicit API indexed writer, including every foreground/background. */
        {CHAR_INFO cells[2000];SMALL_RECT area={0,0,79,24};
            for(index=0;index<2000;++index){cells[index].Char.UnicodeChar=L'X';cells[index].Attributes=(WORD)(index%256);}
            CHECK(WriteConsoleOutputW(source,cells,(COORD){80,25},(COORD){0,0},&area));
            inspect(frontend,source,visible,pass?"api-custom-palette":"api-default-palette",attrs);}
    }
done:
    if(request)CloseHandle(request);
    if(waits[1])CHECK(finish_producer(waits[1]));
    if(waits[0])CloseHandle(waits[0]);
    raw_outputs(writer,report);
    if(source!=INVALID_HANDLE_VALUE)CloseHandle(source);
    if(visible)CloseHandle(visible);
    if(frontend){ntcon_exe_finish(frontend);CHECK(!ntcon_exe_frontend_session_destroy(frontend));}
    if(original){CHECK(GetConsoleScreenBufferInfoEx(original,&restored));CHECK(!memcmp(initial.ColorTable,restored.ColorTable,sizeof(initial.ColorTable)));CloseHandle(original);}
    fprintf(logfile,"RESULT checks=%u failures=%u\n",checks,failures);fclose(logfile);return failures?1:0;
}
#endif
int main(int argc,char **argv)
{
    if(argc==3 && !strcmp(argv[1],"--batch"))return emit_batch(argv[2]);
    if(argc==4 && !strcmp(argv[1],"--emit")){int i=atoi(argv[2]);return i>=0&&i<4?emit(i,atoi(argv[3])):2;}
#ifndef VT_PRODUCER_ONLY
    if(argc==4){
        char report[2048];
        if(sprintf_s(report,sizeof(report),"%s.x64",argv[1])<0)return 2;
        int first=verify(argv[1],argv[2]);
        int second=verify(report,argv[3]);
        return first?first:second;
    }
#endif
    return 2;
}
