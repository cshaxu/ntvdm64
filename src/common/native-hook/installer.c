#include "common/native-hook/installer.h"
#include "lib-win32/handle/duplicate.h"
#include "lib-win32/file/identity.h"
#include "lib-win32/process-hook/staging.h"
#include "lib-win32/process-hook/payload.h"
#include "lib-win32/process-hook/helper.h"
#include "lib-win32/process-image/native_image.h"
#include "lib-win32/process-image/image.h"
#include "lib-win32/process-image/resource_id.h"
#include <wchar.h>
#include <stdio.h>
DWORD nthook_abort_child(PROCESS_INFORMATION *child,DWORD startup_error)
{
    DWORD error=ERROR_SUCCESS;
    if(child->hProcess) {
        BOOL terminated=TerminateProcess(child->hProcess,startup_error);
        DWORD termination_error=terminated ? ERROR_SUCCESS : GetLastError();
        /* Failed termination must not turn into an infinite wait. A racing
         * natural exit is nevertheless a completed rollback. */
        DWORD wait=WaitForSingleObject(child->hProcess,terminated ? 5000 : 0);
        if(wait!=WAIT_OBJECT_0) {
            error=termination_error ? termination_error :
                wait==WAIT_TIMEOUT ? ERROR_TIMEOUT : GetLastError();
            char message[160];
            sprintf_s(message,sizeof(message),
                "Native child rollback unconfirmed: pid=%lu startup=%lu cleanup=%lu\n",
                child->dwProcessId,startup_error,error);
            OutputDebugStringA(message);
        }
    }
    if(child->hThread)CloseHandle(child->hThread);
    if(child->hProcess)CloseHandle(child->hProcess);
    ZeroMemory(child,sizeof(*child));
    SetLastError(startup_error);
    return error;
}
DWORD nthook_launcher_target(HANDLE child,const nthook_context *context,BOOL *launcher)
{
    WCHAR actual[MAX_PATH+32];DWORD error=ERROR_SUCCESS;
    if(!child || !context || !launcher)return ERROR_INVALID_PARAMETER;
    *launcher=FALSE;
    error=win32_native_process_path(child,actual,MAX_PATH+32);
    if(error)return error;
    return win32_file_same(actual,context->launcher,launcher);
}
/* Runs inside the target-width helper. The process handle is borrowed from the
 * generic handoff and must already identify the still-suspended child. */
DWORD nthook_helper_apply(HANDLE child,const void *packet,DWORD bytes,PCWSTR dll,void *unused)
{
    nthook_context context;WORD machine=0;DWORD error;char path[MAX_PATH*2];BOOL lossy=FALSE;
    PCWSTR expected;(void)unused;
    error=win32_process_image_machine(child,&machine);if(error)return error;
    if(machine!=(sizeof(void *)==8?IMAGE_FILE_MACHINE_AMD64:IMAGE_FILE_MACHINE_I386))return ERROR_BAD_EXE_FORMAT;
    error=nthook_context_parse(&context,packet,bytes,machine);if(error)return error;
    expected=machine==IMAGE_FILE_MACHINE_AMD64?context.hook64:context.hook;
    if(!dll || _wcsicmp(expected,dll))return ERROR_INVALID_NAME;
    if(context.mode!=NATIVE_HOOK_INTERCEPT)return ERROR_INVALID_DATA;
    if(!WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,expected,-1,path,sizeof(path),NULL,&lossy) || lossy)
        return ERROR_NO_UNICODE_TRANSLATION;
    return process_hook_stage_process(child,path,packet,bytes);
}
DWORD nthook_install(HANDLE child,const nthook_context *context,DWORD mode)
{
    native_hook_packet packet={0};
    HANDLE attached[2]={NULL,NULL};DWORD error;
    char dll[MAX_PATH*2];BOOL default_char=FALSE;WORD machine=0;PCWSTR hook;
    if(!child || !context || (mode!=NATIVE_HOOK_INTERCEPT && mode!=NATIVE_HOOK_LAUNCHER) ||
        !!context->frontend!=!!context->execution ||
        (context->creation_flags & ~NATIVE_HOOK_CREATION_FLAGS))return ERROR_INVALID_PARAMETER;
    error=win32_process_image_machine(child,&machine);
    if(error)return error;
    hook=machine==IMAGE_FILE_MACHINE_AMD64 ? context->hook64 : context->hook;
    PCWSTR paths[]={context->launcher,context->hook,context->hook64};
    packet.bytes=NATIVE_HOOK_HEADER;
    for(unsigned i=0;i<ARRAYSIZE(paths);++i) {
        size_t length=wcsnlen_s(paths[i],MAX_PATH);
        if(!length || length==MAX_PATH)return ERROR_INVALID_DATA;
        DWORD size=(DWORD)((length+1)*sizeof(WCHAR));
        memcpy((BYTE *)&packet+packet.bytes,paths[i],size);
        packet.bytes+=size;
    }
    if(mode==NATIVE_HOOK_INTERCEPT) {
        BOOL launcher=FALSE;
        error=nthook_launcher_target(child,context,&launcher);
        if(error)return error;
        /* The actual pinned launcher receives context only, including when
         * NTVWM itself creates it. Never install its own interception DLL. */
        if(launcher)mode=NATIVE_HOOK_LAUNCHER;
    }
    if(context->creation_flags && mode!=NATIVE_HOOK_LAUNCHER)return ERROR_INVALID_PARAMETER;
    error=win32_match_version(mode==NATIVE_HOOK_LAUNCHER ? context->launcher : hook);
    if(error)return error;
    if(mode==NATIVE_HOOK_INTERCEPT) {
        if(!WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,hook,-1,dll,sizeof(dll),NULL,&default_char) ||
            default_char)return ERROR_NO_UNICODE_TRANSLATION;
    }
    for(DWORD i=0;i<2;++i) {
        HANDLE source=i?context->execution:context->frontend;
        if(source && (error=win32_handle_duplicate(GetCurrentProcess(),source,child,&attached[i])))goto failed;
    }
    packet.version=NATIVE_HOOK_VERSION;
    packet.mode=mode;
    packet.machine=machine;
    packet.run16_id=context->run16_id;
    packet.flags=context->creation_flags;
    packet.frontend=(ULONG_PTR)attached[0];
    packet.execution=(ULONG_PTR)attached[1];
    if(mode==NATIVE_HOOK_LAUNCHER)
        error=process_hook_payload_write(child,&packet,packet.bytes);
    else if(machine==(sizeof(void *)==8?IMAGE_FILE_MACHINE_AMD64:IMAGE_FILE_MACHINE_I386))
        error=process_hook_stage_process(child,dll,&packet,packet.bytes);
    else
        error=process_hook_install_helper(child,hook,&packet,packet.bytes,CreateProcessW);
    if(!error)return ERROR_SUCCESS;
failed:
    for(DWORD i=0;i<2;++i)win32_handle_close_remote(child,attached[i]);
    return error;
}
