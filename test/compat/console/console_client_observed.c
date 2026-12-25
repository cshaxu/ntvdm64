#include "../../lib-win32/pipe/observed_interface.h"
#include "compat/console/console_services_interface.h"
/* Observe the current compatibility service publication boundary; never
 * substitute the transport or alter its reply/failure. */
static DWORD compat_console_test_observed_worker_exchange(compat_console_ntcon_worker_client *,compat_console_io_request *,compat_console_io_reply *);
static DWORD compat_console_test_observed_worker_video(compat_console_ntcon_worker_client *,const compat_console_video_description *,const void *,const compat_console_io_state *);
#define compat_console_ntcon_worker_exchange compat_console_test_observed_worker_exchange
#define compat_console_ntcon_worker_video compat_console_test_observed_worker_video
#include "compat/console/vga.c"
#include "compat/console/text_io.c"
#undef compat_console_ntcon_worker_exchange
#undef compat_console_ntcon_worker_video
#undef WriteFile
static DWORD compat_console_test_observed_worker_exchange(compat_console_ntcon_worker_client *client,
    compat_console_io_request *request,compat_console_io_reply *reply)
{
    static LONG cursor_calls;
    DWORD error=compat_console_ntcon_worker_exchange(client,request,reply);
    if(request->operation==COMPAT_CONSOLE_IO_CURSOR_POSITION &&
        InterlockedIncrement(&cursor_calls)<=1000) {
        char prefix[MAX_PATH],path[MAX_PATH];FILE *file=NULL;void *frames[20];
        DWORD length=GetEnvironmentVariableA("MVDM_TEST_CONSOLE_WIRE_PATH",prefix,MAX_PATH);
        USHORT count=CaptureStackBackTrace(0,20,frames,NULL),index;
        if(length && length<MAX_PATH &&
            snprintf(path,MAX_PATH,"%s-%lu.cursor-stack",prefix,GetCurrentProcessId())>0 &&
            !fopen_s(&file,path,"a") && file) {
            fprintf(file,"time=%llu base=%p x=%ld y=%ld",GetTickCount64(),
                GetModuleHandleW(NULL),request->state.x,request->state.y);
            for(index=0;index<count;++index)fprintf(file," %p",frames[index]);
            fputc('\n',file);fclose(file);
        }
    }
    lib_win32_pipe_test_observed_console_log("begin",client->pipe,TRUE,request,
        offsetof(compat_console_io_request,data),0,error);
    return error;
}
static DWORD compat_console_test_observed_worker_video(compat_console_ntcon_worker_client *client,
    const compat_console_video_description *description,const void *payload,const compat_console_io_state *snapshot)
{
    compat_console_io_request record={0};
    DWORD error=compat_console_ntcon_worker_video(client,description,payload,snapshot);
    record.version=COMPAT_CONSOLE_IO_VERSION;record.generation=client->generation;
    record.sequence=client->sequence;record.operation=COMPAT_CONSOLE_IO_VIDEO_BEGIN;
    record.state.x=description ? (int32_t)description->kind : -1;
    record.state.y=description ? (int32_t)description->bytes : 0;
    if(!error && description && description->kind==COMPAT_CONSOLE_VIDEO_TEXT_FRAME) {
        char prefix[MAX_PATH],path[MAX_PATH];HANDLE file;DWORD written;
        DWORD length=GetEnvironmentVariableA("MVDM_TEST_CONSOLE_WIRE_PATH",prefix,MAX_PATH);
        if(length && length<MAX_PATH &&
            snprintf(path,MAX_PATH,"%s-%lu-%lu-%lu.frame",prefix,GetCurrentProcessId(),client->generation,client->sequence)>0) {
            file=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,0,NULL);
            if(file!=INVALID_HANDLE_VALUE) {
                WriteFile(file,description,sizeof(*description),&written,NULL);
                WriteFile(file,payload,description->bytes,&written,NULL);CloseHandle(file);
            }
        }
    }
    lib_win32_pipe_test_observed_console_log("begin",client->pipe,TRUE,&record,
        offsetof(compat_console_io_request,data),0,error);
    return error;
}
