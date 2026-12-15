/* Test-only wrapper of the actual client. No replaced result or payload. */
#include <windows.h>
#include <rpc.h>
#include <stdio.h>
#include "service.h"
#include <stdint.h>
#include <string.h>
static void note(const char *stage,DWORD result,ULONG a,ULONG b,ULONG c)
{
    DWORD saved=GetLastError(),written;HANDLE file;char path[MAX_PATH],line[256];
    DWORD n=GetEnvironmentVariableA("NTVDM_COMMAND_DIAGNOSTIC",path,sizeof(path));
    if(!n || n>=sizeof(path) || !strstr(path,"\\build\\M0-T436\\S2\\")){SetLastError(saved);return;}
    file=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,
        OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file!=INVALID_HANDLE_VALUE) {
        /* Literal stages plus seven bounded32-bit numbers fit256 bytes. */
        int count=wsprintfA(line,
            "pid=%lu tid=%lu stage=%s result=%lu last=%lu a=%lu b=%lu c=%lu\r\n",
            GetCurrentProcessId(),GetCurrentThreadId(),stage,result,saved,a,b,c);
        if(count>0)WriteFile(file,line,(DWORD)count,&written,NULL);
        CloseHandle(file);
    }
    SetLastError(saved);
}
static error_status_t traced_get(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,HANDLE process,
    unsigned long generation,unsigned long bytes,byte *request,
    unsigned long *wait_count,HANDLE **waits,unsigned long *pipe_mask,
    unsigned long *pipe_count,HANDLE **pipes,unsigned long *file_mask,
    unsigned long *file_count,HANDLE **files,unsigned long *reply_bytes,byte **reply);
struct _BASE_API_MSG;
static BOOL traced_apply(const void *,uint32_t,uint32_t,uint32_t,struct _BASE_API_MSG *,uint64_t *);
#define Client_Get traced_get
#define OpenNtBaseApplyGetCommand traced_apply
#define OpenNtBaseClientSetCommandBinding diagnostic_actual_binding
#include "../../../src/common/base_srv/base_rpc_client_launch.c"
#undef Client_Get
#undef OpenNtBaseApplyGetCommand
#undef OpenNtBaseClientSetCommandBinding
BOOL OpenNtBaseApplyGetCommand(const void *,uint32_t,uint32_t,uint32_t,PBASE_API_MSG,uint64_t *);
static error_status_t traced_get(PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,HANDLE process,
    unsigned long generation,unsigned long bytes,byte *request,
    unsigned long *wait_count,HANDLE **waits,unsigned long *pipe_mask,
    unsigned long *pipe_count,HANDLE **pipes,unsigned long *file_mask,
    unsigned long *file_count,HANDLE **files,unsigned long *reply_bytes,byte **reply)
{
    error_status_t result=Client_Get(async,binding,connection,process,generation,bytes,request,
        wait_count,waits,pipe_mask,pipe_count,pipes,file_mask,file_count,files,reply_bytes,reply);
    /* Outputs are unavailable until the real caller completes the async call. */
    note("rpc-get-issued",result,0,0,0);
    return result;
}
static BOOL traced_apply(const void *data,uint32_t bytes,uint32_t generation,
    uint32_t request,PBASE_API_MSG message,uint64_t *direct)
{
    BOOL result=OpenNtBaseApplyGetCommand(data,bytes,generation,request,message,direct);
    note("decode",result,result ? message->ReturnValue : 0,bytes,
        result ? message->u.GetNextVDMCommand.VDMState : 0);
    return result;
}
static opennt_base_console_activate saved_ready;
static DWORD traced_ready(struct compat_console_activation *context, BOOL active)
{
    DWORD result=saved_ready(context,active);note("command-ready",result,0,0,0);return result;
}
void OpenNtBaseClientSetCommandBinding(opennt_base_console_activate ready,
    struct compat_console_activation *context)
{
    saved_ready=ready;diagnostic_actual_binding(ready ? traced_ready : NULL,context);
}
