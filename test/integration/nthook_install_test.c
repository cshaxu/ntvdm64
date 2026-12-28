#include "nthook-dll/hook.h"
#include "lib-win32/process-hook/helper_interface.h"
#include "lib-win32/process-launch/child_interface.h"
#include "lib-win32/process-hook/payload_interface.h"
#include <stdio.h>
#include <wchar.h>
static unsigned assertions;
static HANDLE fault_target,fault_helper;
static unsigned helper_fault;
static void check(BOOL condition,PCSTR message)
{
    ++assertions;
    if(!condition){fprintf(stderr,"FAIL: %s (%lu)\n",message,GetLastError());ExitProcess(1);}
}
static void rollback_cases(PCWSTR image)
{
    for(unsigned kind=0;kind<4;++kind) {
        STARTUPINFOW startup={sizeof(startup)};PROCESS_INFORMATION target={0};
        WCHAR command[MAX_PATH+32];HANDLE witness=NULL;
        swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" held-helper",image);
        check(CreateProcessW(image,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&target),"create rollback target");
        check(DuplicateHandle(GetCurrentProcess(),target.hProcess,GetCurrentProcess(),
            &witness,0,FALSE,DUPLICATE_SAME_ACCESS),"pin rollback identity");
        if(kind==0) {
            PROCESS_INFORMATION original=target;
            check(!lib_win32_process_launch_commit(&target,0,FALSE),"commit preserves caller suspension");
            check(target.hProcess==original.hProcess && target.hThread==original.hThread &&
                target.dwProcessId==original.dwProcessId && target.dwThreadId==original.dwThreadId,
                "successful commit retains caller ownership");
            check(SuspendThread(target.hThread)==1,"commit retains original suspend count");
            check(ResumeThread(target.hThread)==2,"restore fixture suspend count");
        }
        if(kind==1) {
            check(TerminateProcess(witness,37),"prepare exited target");
            check(WaitForSingleObject(witness,10000)==WAIT_OBJECT_0,"prepare confirmed exit");
        } else if(kind==2) {
            HANDLE limited=NULL;
            check(DuplicateHandle(GetCurrentProcess(),target.hProcess,GetCurrentProcess(),
                &limited,SYNCHRONIZE,FALSE,0),"remove termination authority for negative case");
            CloseHandle(target.hProcess);target.hProcess=limited;
        } else if(kind==3) {
            HANDLE limited=NULL;
            check(DuplicateHandle(GetCurrentProcess(),target.hThread,GetCurrentProcess(),
                &limited,SYNCHRONIZE,FALSE,0),"remove resume authority for negative case");
            CloseHandle(target.hThread);target.hThread=limited;
        }
        DWORD expected=kind==3 ? ERROR_ACCESS_DENIED : ERROR_DLL_INIT_FAILED;
        ULONGLONG begin=GetTickCount64();
        DWORD cleanup=lib_win32_process_launch_commit(&target,kind==3 ? 0 : expected,kind==3),saved=GetLastError();
        check(saved==expected,"preserve startup or resume failure");
        check(!target.hProcess && !target.hThread && !target.dwProcessId && !target.dwThreadId,
            "rollback consumes and clears unpublished output");
        check(cleanup==expected,"return original startup error after rollback");
        if(kind==2) {
            check(GetTickCount64()-begin<2000,"failed termination does not wait indefinitely");
            check(WaitForSingleObject(witness,0)==WAIT_TIMEOUT,"failed rollback is not reported as exit");
            check(TerminateProcess(witness,37),"test owner retires denied target");
            check(WaitForSingleObject(witness,10000)==WAIT_OBJECT_0,"join denied test target");
        } else {
            DWORD code=0;
            check(WaitForSingleObject(witness,0)==WAIT_OBJECT_0,"successful rollback confirms exit before return");
            check(GetExitCodeProcess(witness,&code) && code==(DWORD)(kind==1 ? 37 : expected),
                "preserve natural exit or supplied abort status");
        }
        CloseHandle(witness);
    }
    printf("NATIVE-ROLLBACK-PASS assertions=%u\n",assertions);fflush(stdout);
}
static DWORD child(PCWSTR mode,PCWSTR next,PCWSTR final)
{
    if(!wcscmp(mode,L"held-helper")) {
        HANDLE never=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!never)return 31;
        WaitForSingleObject(never,INFINITE);CloseHandle(never);return 32;
    }
    common_native_hook_context context={0};BOOL found=FALSE;DWORD context_error=0;
    HMODULE hook=GetModuleHandleW(sizeof(void *)==8 ? L"nthook64.dll" : L"nthook32.dll");
    if(!hook)context_error=common_native_hook_context_read(&context,&found);
    if(!wcscmp(mode,L"invalid"))return found && context_error==ERROR_INVALID_DATA ? 0 : 28;
    if(!hook && (context_error || !found)){fprintf(stderr,"context missing mode=%ls hook=%p error=%lu found=%d\n",mode,hook,context_error,found);return 10;}
    if(!wcscmp(mode,L"separate-context"))
        return context.mode==COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER &&
            context.creation_flags==CREATE_SEPARATE_WOW_VDM ? 0 : 29;
    if(!wcscmp(mode,L"context")) {
        if(hook || context.mode!=COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER)return 11;
        DWORD flags;
        if(!GetHandleInformation(context.frontend,&flags) || flags&HANDLE_FLAG_INHERIT ||
           !SetEvent(context.frontend) || !SetEvent(context.execution))return 12;
        return 0;
    }
    /* A successful process attach with a context requires intercept mode. */
    if(!hook)return 13;
    BOOL gui=!wcscmp(mode,L"gui");
    if(!wcscmp(mode,L"grandchild"))return 0;
    if(gui || !wcscmp(mode,L"legacy-request")) {
        WCHAR self[MAX_PATH],current[MAX_PATH],temporary[MAX_PATH]={0},legacy[MAX_PATH]={0};
        WCHAR long_directory[1024]={0},long_legacy[1024]={0};unsigned long_segments=0;
        WCHAR command[256]=L"legacy.com";
        /* A GUI parent has no console to inherit. Keep the request flags
         * intact and hide the fixture's implicit console at creation. */
        STARTUPINFOW local_startup={.cb=sizeof(local_startup),.dwFlags=STARTF_USESHOWWINDOW,.wShowWindow=SW_HIDE};
        STARTUPINFOA ansi_startup={.cb=sizeof(ansi_startup),.dwFlags=STARTF_USESHOWWINDOW,.wShowWindow=SW_HIDE};
        PROCESS_INFORMATION local_process={0};
        DWORD result=ERROR_INVALID_DATA;
        static const BYTE dos_program[]={0xcd,0x20};
        HANDLE file=INVALID_HANDLE_VALUE;DWORD written=0;
        if(!GetModuleFileNameW(NULL,self,ARRAYSIZE(self)) ||
           !GetCurrentDirectoryW(ARRAYSIZE(current),current) ||
           swprintf_s(temporary,ARRAYSIZE(temporary),L"%ls\\nthook-identity-%lu",
               current,GetCurrentProcessId())<0 || !CreateDirectoryW(temporary,NULL) ||
           swprintf_s(legacy,ARRAYSIZE(legacy),L"%ls\\legacy.com",temporary)<0 ||
           !SetCurrentDirectoryW(temporary)) goto native_identity_done;
        file=CreateFileW(legacy,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file==INVALID_HANDLE_VALUE || !WriteFile(file,dos_program,sizeof(dos_program),&written,NULL) ||
           written!=sizeof(dos_program)) goto native_identity_done;
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
        /* Application-only: the explicit application field selects the image,
         * while a missing command field leaves BaseCheckVDM's tail empty. */
        if(!CreateProcessW(legacy,NULL,NULL,NULL,FALSE,0,NULL,NULL,
            &local_startup,&local_process)) {result=GetLastError();goto native_identity_done;}
        if(WaitForSingleObject(local_process.hProcess,10000)==WAIT_OBJECT_0 &&
            GetExitCodeProcess(local_process.hProcess,&result) && result==(gui ? 45u : 41u)) result=0;
        else if(!result)result=ERROR_INVALID_DATA;
        CloseHandle(local_process.hThread);CloseHandle(local_process.hProcess);
        if(gui)goto native_identity_done;
        if(!result) {
            /* Both fields: the explicit application wins even when argv[0]
             * differs, and the tail begins after command's first token. */
            wcscpy_s(command,ARRAYSIZE(command),L"custom-name /explicit");
            ZeroMemory(&local_process,sizeof(local_process));
            if(!CreateProcessW(legacy,command,NULL,NULL,FALSE,0,NULL,NULL,
                &local_startup,&local_process)) {result=GetLastError();goto native_identity_done;}
            if(WaitForSingleObject(local_process.hProcess,10000)!=WAIT_OBJECT_0) {
                TerminateProcess(local_process.hProcess,ERROR_TIMEOUT);result=ERROR_TIMEOUT;
            } else if(!GetExitCodeProcess(local_process.hProcess,&result) || result!=42) {
                if(!result)result=ERROR_INVALID_DATA;
            } else result=0;
            CloseHandle(local_process.hThread);CloseHandle(local_process.hProcess);
        }
        if(!result) {
            swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" /command-only",legacy);
            ZeroMemory(&local_process,sizeof(local_process));
            if(!CreateProcessW(NULL,command,NULL,NULL,FALSE,0,NULL,NULL,
                &local_startup,&local_process)) {result=GetLastError();goto native_identity_done;}
            if(WaitForSingleObject(local_process.hProcess,10000)!=WAIT_OBJECT_0) {
                TerminateProcess(local_process.hProcess,ERROR_TIMEOUT);result=ERROR_TIMEOUT;
            } else if(!GetExitCodeProcess(local_process.hProcess,&result) || result!=43) {
                if(!result)result=ERROR_INVALID_DATA;
            } else result=0;
            CloseHandle(local_process.hThread);CloseHandle(local_process.hProcess);
        }
        if(!result) {
            char ansi_application[MAX_PATH*2],ansi_command[256];
            if(!WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,legacy,-1,
                ansi_application,ARRAYSIZE(ansi_application),NULL,NULL) ||
               !WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,
                L"custom-name /explicit",-1,ansi_command,ARRAYSIZE(ansi_command),NULL,NULL)) {
                result=ERROR_NO_UNICODE_TRANSLATION;goto native_identity_done;
            }
            ZeroMemory(&local_process,sizeof(local_process));
            if(!CreateProcessA(ansi_application,ansi_command,NULL,NULL,FALSE,0,NULL,NULL,
                &ansi_startup,&local_process)) {result=GetLastError();goto native_identity_done;}
            if(WaitForSingleObject(local_process.hProcess,10000)!=WAIT_OBJECT_0) {
                TerminateProcess(local_process.hProcess,ERROR_TIMEOUT);result=ERROR_TIMEOUT;
            } else if(!GetExitCodeProcess(local_process.hProcess,&result) || result!=42) {
                if(!result)result=ERROR_INVALID_DATA;
            } else result=0;
            CloseHandle(local_process.hThread);CloseHandle(local_process.hProcess);
        }
        for(unsigned variant=0;!result && variant<2;++variant) {
            ZeroMemory(&local_process,sizeof(local_process));
            BOOL created;
            if(variant) {
                char application_a[MAX_PATH*2],command_a[]="custom /separate";
                if(!WideCharToMultiByte(CP_ACP,0,legacy,-1,application_a,
                    ARRAYSIZE(application_a),NULL,NULL)) {result=GetLastError();break;}
                created=CreateProcessA(application_a,command_a,NULL,NULL,FALSE,
                    CREATE_SEPARATE_WOW_VDM,NULL,NULL,&ansi_startup,&local_process);
            } else {
                wcscpy_s(command,ARRAYSIZE(command),L"custom /separate");
                created=CreateProcessW(legacy,command,NULL,NULL,FALSE,
                    CREATE_SEPARATE_WOW_VDM,NULL,NULL,&local_startup,&local_process);
            }
            if(!created){result=GetLastError();break;}
            if(WaitForSingleObject(local_process.hProcess,10000)!=WAIT_OBJECT_0) {
                TerminateProcess(local_process.hProcess,ERROR_TIMEOUT);result=ERROR_TIMEOUT;
            } else if(!GetExitCodeProcess(local_process.hProcess,&result) || result!=44) {
                if(!result)result=ERROR_INVALID_DATA;
            } else result=0;
            CloseHandle(local_process.hThread);CloseHandle(local_process.hProcess);
        }
        if(!result) {
            /* The Hook's selected-image buffer must not inherit Run16's
             * MAX_PATH CLI limit. Use an extended absolute DOS image path
             * longer than MAX_PATH; the emitted Run16 request stays bounded
             * by CreateProcess's 32767-character command contract. */
            if(swprintf_s(long_directory,ARRAYSIZE(long_directory),L"\\\\?\\%ls",temporary)<0)
                {result=ERROR_FILENAME_EXCED_RANGE;goto native_identity_done;}
            while(long_segments<12u) {
                size_t used=wcslen(long_directory);
                if(swprintf_s(long_directory+used,ARRAYSIZE(long_directory)-used,
                    L"\\capacity-segment-012345")<0 ||
                   (!CreateDirectoryW(long_directory,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS)) {
                    result=GetLastError();goto native_identity_done;
                }
                ++long_segments;
            }
            if(swprintf_s(long_legacy,ARRAYSIZE(long_legacy),L"%ls\\legacy.com",long_directory)<0 ||
               (file=CreateFileW(long_legacy,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL))==INVALID_HANDLE_VALUE ||
               !WriteFile(file,dos_program,sizeof(dos_program),&written,NULL) || written!=sizeof(dos_program)) {
                result=GetLastError();goto native_identity_done;
            }
            CloseHandle(file);file=INVALID_HANDLE_VALUE;ZeroMemory(&local_process,sizeof(local_process));
            if(!CreateProcessW(long_legacy,NULL,NULL,NULL,FALSE,0,NULL,NULL,&local_startup,&local_process)) {
                result=GetLastError();goto native_identity_done;
            }
            if(WaitForSingleObject(local_process.hProcess,10000)!=WAIT_OBJECT_0) {
                TerminateProcess(local_process.hProcess,ERROR_TIMEOUT);result=ERROR_TIMEOUT;
            } else if(!GetExitCodeProcess(local_process.hProcess,&result) || result!=41) {
                if(!result)result=ERROR_INVALID_DATA;
            } else result=0;
            CloseHandle(local_process.hThread);CloseHandle(local_process.hProcess);
        }
native_identity_done:
        if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
        if(long_legacy[0])DeleteFileW(long_legacy);
        while(long_segments) {
            WCHAR *slash;
            RemoveDirectoryW(long_directory);--long_segments;
            slash=wcsrchr(long_directory,L'\\');if(!slash)break;*slash=0;
        }
        SetCurrentDirectoryW(current);
        if(legacy[0]) DeleteFileW(legacy);
        if(temporary[0]) RemoveDirectoryW(temporary);
        return result;
    }
    if(!wcscmp(mode,L"attributes-leaf")) {
        WCHAR value[128],directory[MAX_PATH],windows[MAX_PATH];DWORD written;
        if(!GetEnvironmentVariableW(L"NTHOOK_TEST",value,128) || wcscmp(value,L"\x4e2d\x6587"))return 21;
        GetCurrentDirectoryW(MAX_PATH,directory);GetWindowsDirectoryW(windows,MAX_PATH);
        if(_wcsicmp(directory,windows))return 22;
        if(!GetEnvironmentVariableW(L"NTHOOK_INCLUDED",value,128) ||
           !SetEvent((HANDLE)(ULONG_PTR)_wcstoui64(value,NULL,10)))return 23;
        /* HANDLE_LIST deliberately excludes this event. Its value remains
         * descriptive environment data only; do not invoke an invalid handle. */
        if(!GetEnvironmentVariableW(L"NTHOOK_EXCLUDED",value,128))return 24;
        return WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),"UNICODE-ATTRIBUTES",18,&written,NULL) && written==18 ? 0 : 24;
    }
    WCHAR image[MAX_PATH],command[2*MAX_PATH];PROCESS_INFORMATION process={0};
    STARTUPINFOW startup={sizeof(startup)};
    // These fixture processes only report through exit codes and pipes.
    DWORD creation=CREATE_SUSPENDED|CREATE_NO_WINDOW;
    GetModuleFileNameW(NULL,image,MAX_PATH);
    WCHAR application[MAX_PATH];wcscpy_s(application,ARRAYSIZE(application),image);
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" grandchild",image);
    if(!wcscmp(mode,L"attributes")) {
        SECURITY_ATTRIBUTES security={sizeof(security),NULL,TRUE};
        HANDLE included=CreateEventW(&security,TRUE,FALSE,NULL),excluded=CreateEventW(&security,TRUE,FALSE,NULL);
        HANDLE input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&security,OPEN_EXISTING,0,NULL);
        HANDLE output=NULL,reader=NULL;SIZE_T bytes=0;DWORD result=25,count=0;
        if(!included || !excluded || input==INVALID_HANDLE_VALUE || !CreatePipe(&reader,&output,&security,0))return 25;
        SetHandleInformation(reader,HANDLE_FLAG_INHERIT,0);
        STARTUPINFOEXW extended={0};extended.StartupInfo.cb=sizeof(extended);
        InitializeProcThreadAttributeList(NULL,1,0,&bytes);
        extended.lpAttributeList=(LPPROC_THREAD_ATTRIBUTE_LIST)HeapAlloc(GetProcessHeap(),0,bytes);
        HANDLE list[3]={included,input,output};
        WCHAR environment[256],windows[MAX_PATH],*cursor=environment;
        int length=swprintf_s(cursor,ARRAYSIZE(environment),L"NTHOOK_TEST=\x4e2d\x6587");
        if(length<0)return 25;cursor+=length+1;
        length=swprintf_s(cursor,ARRAYSIZE(environment)-(cursor-environment),L"NTHOOK_INCLUDED=%llu",(unsigned long long)(ULONG_PTR)included);
        if(length<0)return 25;cursor+=length+1;
        length=swprintf_s(cursor,ARRAYSIZE(environment)-(cursor-environment),L"NTHOOK_EXCLUDED=%llu",(unsigned long long)(ULONG_PTR)excluded);
        if(length<0)return 25;cursor+=length+1;*cursor=0;GetWindowsDirectoryW(windows,MAX_PATH);
        extended.StartupInfo.dwFlags=STARTF_USESTDHANDLES;
        extended.StartupInfo.hStdInput=input;extended.StartupInfo.hStdOutput=extended.StartupInfo.hStdError=output;
        swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" attributes-leaf",image);
        BOOL initialized=extended.lpAttributeList && InitializeProcThreadAttributeList(extended.lpAttributeList,1,0,&bytes);
        BOOL created=initialized && UpdateProcThreadAttribute(extended.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,list,sizeof(list),NULL,NULL) &&
            CreateProcessW(image,command,NULL,NULL,TRUE,creation|CREATE_UNICODE_ENVIRONMENT|EXTENDED_STARTUPINFO_PRESENT,
                environment,windows,&extended.StartupInfo,&process);
        if(initialized)DeleteProcThreadAttributeList(extended.lpAttributeList);
        if(extended.lpAttributeList)HeapFree(GetProcessHeap(),0,extended.lpAttributeList);
        CloseHandle(output);CloseHandle(input);
        if(created) {
            if(ResumeThread(process.hThread)!=1)result=26;
            else if(WaitForSingleObject(process.hProcess,10000)==WAIT_OBJECT_0)GetExitCodeProcess(process.hProcess,&result);
            else TerminateProcess(process.hProcess,25);
            CloseHandle(process.hThread);CloseHandle(process.hProcess);
            char text[32]={0};ReadFile(reader,text,sizeof(text),&count,NULL);
            if(!result && (count!=18 || memcmp(text,"UNICODE-ATTRIBUTES",18) ||
                WaitForSingleObject(included,0)!=WAIT_OBJECT_0 || WaitForSingleObject(excluded,0)!=WAIT_TIMEOUT))result=27;
        }
        CloseHandle(reader);CloseHandle(included);CloseHandle(excluded);return result;
    }
    if(!wcscmp(mode,L"alternate")) {
        if(!next || !final)return 33;
        wcscpy_s(application,ARRAYSIZE(application),next);
        swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" alternate-leaf \"%ls\"",next,final);
    } else if(!wcscmp(mode,L"alternate-leaf")) {
        if(!next)return 34;
        wcscpy_s(application,ARRAYSIZE(application),next);
        swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" grandchild",next);
    } else if(!wcscmp(mode,L"cmd")) {
        WCHAR windows[MAX_PATH];if(!GetWindowsDirectoryW(windows,MAX_PATH))return 19;
        swprintf_s(application,ARRAYSIZE(application),L"%ls\\%ls\\cmd.exe",windows,sizeof(void *)==8 ? L"System32" : L"SysWOW64");
        swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" /d /s /c \"\"%ls\" grandchild\"",application,image);
    } else if(!wcscmp(mode,L"gui-to-cui") || !wcscmp(mode,L"cui-to-gui")) {
        WCHAR *slash=wcsrchr(application,L'\\');
        wcscpy_s(slash+1,MAX_PATH-(slash+1-application),
            !wcscmp(mode,L"gui-to-cui") ? L"nthook-install-test.exe" : L"nthook-gui-test.exe");
        swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" %ls",application,
            !wcscmp(mode,L"cui-to-gui") ? L"gui" : L"grandchild");
    }
    if(!wcscmp(mode,L"ansi")) {
        char ansi_image[MAX_PATH*2],ansi_command[MAX_PATH*4];STARTUPINFOA ansi_startup={sizeof(ansi_startup)};
        if(!WideCharToMultiByte(CP_ACP,0,application,-1,ansi_image,sizeof(ansi_image),NULL,NULL) ||
           !WideCharToMultiByte(CP_ACP,0,command,-1,ansi_command,sizeof(ansi_command),NULL,NULL))return 20;
        if(!CreateProcessA(ansi_image,ansi_command,NULL,NULL,FALSE,creation,NULL,NULL,&ansi_startup,&process))return 16;
    } else if(!CreateProcessW(application,command,NULL,NULL,FALSE,creation,NULL,NULL,&startup,&process))return 16;
    if(WaitForSingleObject(process.hProcess,0)!=WAIT_TIMEOUT)return 17;
    ResumeThread(process.hThread);CloseHandle(process.hThread);
    DWORD result=18;
    if(WaitForSingleObject(process.hProcess,10000)==WAIT_OBJECT_0)GetExitCodeProcess(process.hProcess,&result);
    else TerminateProcess(process.hProcess,18);
    CloseHandle(process.hProcess);return result;
}
static DWORD run(PCWSTR image,PCWSTR mode,common_native_hook_context *context,DWORD install_mode)
{
    WCHAR command[2*MAX_PATH];PROCESS_INFORMATION process={0};STARTUPINFOW startup={sizeof(startup)};
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" %ls",image,mode);
    check(CreateProcessW(image,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&startup,&process),"create suspended no-inherit child");
    common_native_hook_context fixture=*context;
    if(install_mode==COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER)wcscpy_s(fixture.launcher,ARRAYSIZE(fixture.launcher),image);
    DWORD error=common_native_hook_install(process.hProcess,&fixture,install_mode),result=MAXDWORD;
    if(error) {
        check(lib_win32_process_launch_commit(&process,error,FALSE)==error,"abort exact unpublished child and retain startup error");
        check(GetLastError()==error,"rollback preserves installer error");
    }
    else {
        check(WaitForSingleObject(process.hProcess,0)==WAIT_TIMEOUT,"installer did not resume child");
        check(ResumeThread(process.hThread)==1,"caller suspension preserved");
        DWORD wait=WaitForSingleObject(process.hProcess,10000);
        if(wait!=WAIT_OBJECT_0)TerminateProcess(process.hProcess,ERROR_TIMEOUT);
        check(wait==WAIT_OBJECT_0,"child completed without timed retry");
        check(GetExitCodeProcess(process.hProcess,&result),"real Windows exit code");
    }
    if(process.hThread)CloseHandle(process.hThread);
    if(process.hProcess)CloseHandle(process.hProcess);
    printf("case=%ls install=%lu exit=%lu\n",mode,error,result);fflush(stdout);
    return error ? error : result;
}
static BOOL WINAPI helper_create(LPCWSTR application,LPWSTR commandline,LPSECURITY_ATTRIBUTES pa,
    LPSECURITY_ATTRIBUTES ta,BOOL inherit,DWORD flags,LPVOID environment,
    LPCWSTR directory,LPSTARTUPINFOW startup,LPPROCESS_INFORMATION process)
{
    (void)application;(void)commandline;
    if(helper_fault==0){SetLastError(ERROR_ACCESS_DENIED);return FALSE;}
    WCHAR image[MAX_PATH],command[MAX_PATH+32];
    if(helper_fault==2 && !TerminateProcess(fault_target,37))return FALSE;
    GetModuleFileNameW(NULL,image,MAX_PATH);
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" held-helper",image);
    BOOL result=CreateProcessW(image,command,pa,ta,inherit,flags,environment,directory,startup,process);
    if(result)check(DuplicateHandle(GetCurrentProcess(),process->hProcess,GetCurrentProcess(),
        &fault_helper,SYNCHRONIZE,FALSE,0),"pin exact injected installer for cleanup proof");
    return result;
}
static void helper_failures(PCWSTR image,const common_native_hook_context *context)
{
    PCWSTR dll=sizeof(void *)==8 ? context->hook : context->hook64;
    const BYTE packet[8]={0,1,2,3,4,5,6,7};
    check(dll && *dll,"select opposite-width installer path");
    for(helper_fault=0;helper_fault<3;++helper_fault) {
        STARTUPINFOW startup={sizeof(startup)};PROCESS_INFORMATION target={0};
        WCHAR command[MAX_PATH+32];swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" grandchild",image);
        check(CreateProcessW(image,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&startup,&target),
            "create exact suspended target for installer failure");
        fault_target=target.hProcess;fault_helper=NULL;
        ULONGLONG started=GetTickCount64();
        DWORD error=lib_win32_process_hook_install_helper(target.hProcess,dll,packet,sizeof(packet),helper_create);
        check(error!=ERROR_SUCCESS,"installer create/timeout/dead-target must fail");
        ULONGLONG elapsed=GetTickCount64()-started;
        check(error==(helper_fault==0 ? ERROR_ACCESS_DENIED :
            helper_fault==1 ? ERROR_TIMEOUT : ERROR_PROCESS_ABORTED),"preserve concrete installer failure");
        if(helper_fault==1)check(elapsed>=9900 && elapsed<15000,"real ten-second finite installer deadline");
        if(fault_helper) {
            check(WaitForSingleObject(fault_helper,0)==WAIT_OBJECT_0,"exact owned helper joined before return");
            CloseHandle(fault_helper);fault_helper=NULL;
        }
        if(helper_fault!=2) {
            check(WaitForSingleObject(target.hProcess,0)==WAIT_TIMEOUT,"installer failure does not kill target");
            check(SuspendThread(target.hThread)==1,"installer failure leaves target suspension unchanged");
            check(ResumeThread(target.hThread)==2,"undo fixture inspection without starting target");
            check(TerminateProcess(target.hProcess,37),"creator aborts exact unpublished target");
        }
        check(WaitForSingleObject(target.hProcess,10000)==WAIT_OBJECT_0,"join exact fixture target");
        CloseHandle(target.hThread);CloseHandle(target.hProcess);fault_target=NULL;
        printf("helper-fault=%u error=%lu elapsed=%llu\n",helper_fault,error,elapsed);
    }
}
static void malformed(PCWSTR image,const common_native_hook_context *context,unsigned mutation)
{
    common_protocol_native_hook_packet fixture={0},*header=&fixture;
    BYTE *data=(BYTE *)&fixture;
    header->version=COMMON_PROTOCOL_NATIVE_HOOK_VERSION;header->mode=COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER;
    header->machine=sizeof(void *)==8 ? IMAGE_FILE_MACHINE_AMD64 : IMAGE_FILE_MACHINE_I386;
    DWORD bytes=COMMON_PROTOCOL_NATIVE_HOOK_HEADER;
    PCWSTR paths[]={context->launcher,context->hook,context->hook64};
    for(unsigned i=0;i<ARRAYSIZE(paths);++i) {
        DWORD size=(DWORD)((wcslen(paths[i])+1)*sizeof(WCHAR));
        memcpy(data+bytes,paths[i],size);
        bytes+=size;
    }
    header->bytes=bytes;
    switch(mutation) {
    case 0:++header->version;break;
    case 1:header->mode=99;break;
    case 2:header->flags=1;break;
    case 3:header->frontend=1;break;
    case 4:header->paths[1]=0;break;
    case 5:header->bytes=MAXDWORD;break;
    case 6:data[bytes-2]=1;break;
    case 7:bytes=COMMON_PROTOCOL_NATIVE_HOOK_HEADER-1;break;
    case 8:header->flags=COMMON_PROTOCOL_NATIVE_HOOK_SEPARATE_WOW;header->mode=COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT;break;
    }
    WCHAR command[2*MAX_PATH];STARTUPINFOW startup={sizeof(startup)};PROCESS_INFORMATION process={0};
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" invalid",image);
    check(CreateProcessW(image,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&startup,&process),"malformed context isolated suspended child");
    check(lib_win32_process_hook_payload_write(process.hProcess,data,bytes)==ERROR_SUCCESS,"copy malformed fixture payload");
    check(ResumeThread(process.hThread)==1,"resume malformed fixture");
    DWORD wait=WaitForSingleObject(process.hProcess,10000),result=MAXDWORD;
    if(wait!=WAIT_OBJECT_0)TerminateProcess(process.hProcess,ERROR_TIMEOUT);
    GetExitCodeProcess(process.hProcess,&result);CloseHandle(process.hThread);CloseHandle(process.hProcess);
    check(wait==WAIT_OBJECT_0 && result==0,"malformed payload rejected, not interpreted as absent");
}
int wmain(int argc,WCHAR **argv)
{
    if(argc==2 && !wcscmp(argv[1],L"rollback")) {
        WCHAR image[MAX_PATH];check(GetModuleFileNameW(NULL,image,MAX_PATH)!=0,"rollback image");
        rollback_cases(image);return 0;
    }
    /* The launcher fixture observes the selected legacy image plus the exact
     * OpenNT BaseCheckVDM-style tail encoded by the Hook. */
    {
        PCWSTR name=wcsrchr(argv[0],L'\\');
        if(!_wcsicmp(name ? name+1 : argv[0],L"hook-legacy-launcher.exe")) {
            PCWSTR image=argc>1 ? wcsrchr(argv[1],L'\\') : NULL;
            BOOL legacy=argc>1 && !_wcsicmp(image ? image+1 : argv[1],L"legacy.com");
            if(argc==2 && legacy) {
                common_native_hook_context seed;BOOL found=FALSE;
                if(common_native_hook_context_read(&seed,&found) || !found || seed.mode!=COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER)return 58;
                return seed.frontend && seed.execution ? 41 : !seed.frontend && !seed.execution ? 45 : 58;
            }
            if(argc==3 && legacy && !wcscmp(argv[2],L"/explicit"))return 42;
            if(argc==3 && legacy && !wcscmp(argv[2],L"/command-only"))return 43;
            if(argc==3 && legacy && !wcscmp(argv[2],L"/separate")) {
                common_native_hook_context seed;BOOL found=FALSE;
                return !common_native_hook_context_read(&seed,&found) && found &&
                    seed.mode==COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER &&
                    seed.creation_flags==CREATE_SEPARATE_WOW_VDM ? 44 : 58;
            }
            return 57;
        }
    }
    if(argc==3 && !wcscmp(argv[1],L"missing-dll")) {
        common_native_hook_context context={0};
        if(common_native_hook_context_paths(&context))return 70;
        if(GetFileAttributesW(context.hook)!=INVALID_FILE_ATTRIBUTES ||
           GetFileAttributesW(context.hook64)!=INVALID_FILE_ATTRIBUTES)return 71;
        context.frontend=CreateEventW(NULL,TRUE,FALSE,NULL);
        context.execution=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!context.frontend || !context.execution)return 72;
        DWORD result=run(argv[2],L"context",&context,COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER);
        BOOL passed=!result && WaitForSingleObject(context.frontend,0)==WAIT_OBJECT_0 &&
            WaitForSingleObject(context.execution,0)==WAIT_OBJECT_0;
        CloseHandle(context.frontend);CloseHandle(context.execution);
        if(!passed)return 73;
        printf("MISSING_HOOK_DLL_PAYLOAD_PASS source=%u\n",(unsigned)(sizeof(void *)*8));
        return 0;
    }
    if(argc==4 && !wcscmp(argv[1],L"alternate"))return (int)child(argv[1],argv[2],argv[3]);
    if(argc==3 && !wcscmp(argv[1],L"alternate-leaf"))return (int)child(argv[1],argv[2],NULL);
    if(argc==2)return (int)child(argv[1],NULL,NULL);
    common_native_hook_context context;WCHAR image[MAX_PATH],gui[MAX_PATH],legacy_launcher[MAX_PATH],saved_launcher[MAX_PATH],*slash;
    check(!common_native_hook_context_paths(&context),"own-package pinned paths");
    GetModuleFileNameW(NULL,image,MAX_PATH);wcscpy_s(gui,ARRAYSIZE(gui),image);
    slash=wcsrchr(gui,L'\\');wcscpy_s(slash+1,MAX_PATH-(slash+1-gui),L"nthook-gui-test.exe");
    context.frontend=CreateEventW(NULL,TRUE,FALSE,NULL);
    context.execution=CreateEventW(NULL,TRUE,FALSE,NULL);
    check(context.frontend && context.execution,"private fixture events");
    check(run(image,L"context",&context,COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER)==0,"context-only payload/no DLL");
    context.creation_flags=CREATE_SEPARATE_WOW_VDM;
    check(run(image,L"separate-context",&context,COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER)==0,
        "existing independent-WOW flag survives launcher payload");
    check(run(image,L"grandchild",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==ERROR_INVALID_PARAMETER,
        "one-shot independent-WOW flag rejected for native interception");
    context.creation_flags=0;
    check(WaitForSingleObject(context.frontend,0)==WAIT_OBJECT_0 &&
          WaitForSingleObject(context.execution,0)==WAIT_OBJECT_0,"recipient-local duplicated events");
    check(run(image,L"nested",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,"CUI immediate descendant propagated");
    wcscpy_s(legacy_launcher,ARRAYSIZE(legacy_launcher),image);slash=wcsrchr(legacy_launcher,L'\\');
    wcscpy_s(slash+1,MAX_PATH-(slash+1-legacy_launcher),L"hook-legacy-launcher.exe");
    check(CopyFileW(image,legacy_launcher,FALSE),"private legacy launcher fixture");
    wcscpy_s(saved_launcher,ARRAYSIZE(saved_launcher),context.launcher);wcscpy_s(context.launcher,ARRAYSIZE(context.launcher),legacy_launcher);
    check(run(image,L"legacy-request",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,
        "legacy Hook selects the image and preserves BaseCheckVDM-style tails");
    check(run(image,L"ansi",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,"ANSI native child propagated");
    check(run(image,L"cmd",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,"actual matching-width CMD propagated immediate child");
    check(run(image,L"attributes",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,"explicit handle list/Unicode environment/CWD/streams preserved");
    check(run(image,L"cui-to-gui",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,"CUI to GUI strips text authority");
    CloseHandle(context.frontend);CloseHandle(context.execution);
    context.frontend=context.execution=NULL;
    check(run(gui,L"nested",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,"GUI immediate descendant propagated");
    check(run(gui,L"gui-to-cui",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,"GUI to CUI propagates compatibility");
    check(run(gui,L"gui",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,"GUI carries no text capability");
    if(argc==3) {
        WCHAR alternating[2*MAX_PATH];
        swprintf_s(alternating,ARRAYSIZE(alternating),L"alternate \"%ls\" \"%ls\"",argv[1],image);
        check(run(image,alternating,&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,
            "ordinary alternating native-width descendants retain actual handles, suspension and matching Hooks");
        check(run(argv[1],L"nested",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,
            "actual opposite-width target loads matching Hook before its immediate child");
        check(run(argv[2],L"nested",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,
            "actual opposite-width GUI target propagates matching Hook");
        check(run(argv[2],L"gui",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==0,
            "opposite-width GUI has no character frontend authority");
        helper_failures(image,&context);
    }
    wcscpy_s(context.launcher,ARRAYSIZE(context.launcher),saved_launcher);DeleteFileW(legacy_launcher);
    for(unsigned i=0;i<9;++i)malformed(image,&context,i);
    context.frontend=(HANDLE)(ULONG_PTR)0x7ffffffe;context.execution=(HANDLE)(ULONG_PTR)0x7ffffffd;
    check(run(image,L"grandchild",&context,COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER)==ERROR_INVALID_HANDLE,"invalid capability fails before handoff");
    context.frontend=context.execution=NULL;
    if(sizeof(void *)==8)wcscat_s(context.hook64,ARRAYSIZE(context.hook64),L".missing");
    else wcscat_s(context.hook,ARRAYSIZE(context.hook),L".missing");
    check(run(image,L"grandchild",&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT)==ERROR_FILE_NOT_FOUND,"missing DLL fails before handoff");
    printf("NTHOOK-INSTALL-PASS assertions=%u\n",assertions);return 0;
}
