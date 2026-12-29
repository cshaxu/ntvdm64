#include <windows.h>
#include "compat/base/process_path_interface.h"
#include <tlhelp32.h>
#include <string.h>
#include <stdio.h>
#include <wchar.h>

/* The metadata-only classifier never executes this target. Runtime tests
 * additionally create a real, unshown window on their private desktop. */

/* The ready event publishes the target PID supplied by the GUI probe itself. */
static BOOL publish_target(PCWSTR stem)
{
    WCHAR name[256];
    HANDLE map;
    DWORD *pid;
    if(swprintf_s(name,ARRAYSIZE(name),L"Local\\%ls-target",stem)<0)return FALSE;
    map=OpenFileMappingW(FILE_MAP_WRITE,FALSE,name);
    if(!map)return GetLastError()==ERROR_FILE_NOT_FOUND;
    pid=MapViewOfFile(map,FILE_MAP_WRITE,0,0,sizeof(*pid));
    if(pid){*pid=GetCurrentProcessId();UnmapViewOfFile(pid);}
    CloseHandle(map);
    return pid!=NULL;
}

static DWORD parent_process_id(DWORD pid)
{
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    PROCESSENTRY32W entry={sizeof(entry)};
    DWORD parent=0;
    if(snapshot==INVALID_HANDLE_VALUE)return 0;
    if(Process32FirstW(snapshot,&entry))do{
        if(entry.th32ProcessID==pid){parent=entry.th32ParentProcessID;break;}
    }while(Process32NextW(snapshot,&entry));
    CloseHandle(snapshot);
    return parent;
}

static BOOL carrier_has_ended(HANDLE target,DWORD pid)
{
    FILETIME target_start,carrier_start,unused[3];
    DWORD parent=parent_process_id(pid);
    HANDLE carrier;
    BOOL ended;
    if(!parent)return FALSE;
    carrier=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,parent);
    if(!carrier)return GetLastError()==ERROR_INVALID_PARAMETER;
    /* A later process may have been assigned the retired launcher's PID. */
    ended=WaitForSingleObject(carrier,0)==WAIT_OBJECT_0 ||
        (GetProcessTimes(target,&target_start,&unused[0],&unused[1],&unused[2]) &&
         GetProcessTimes(carrier,&carrier_start,&unused[0],&unused[1],&unused[2]) &&
         CompareFileTime(&carrier_start,&target_start)>0);
    CloseHandle(carrier);
    return ended;
}

static BOOL observe_gui_survival(PCWSTR image,PCWSTR launcher,BOOL full)
{
    WCHAR stem[64],name[128],line[MAX_PATH*2+128],actual[MAX_PATH];
    STARTUPINFOW startup={.cb=sizeof(startup),.dwFlags=STARTF_USESHOWWINDOW,.wShowWindow=SW_HIDE};
    PROCESS_INFORMATION launch={0};
    HANDLE ready=NULL,release=NULL,map=NULL,target=NULL;
    DWORD *pid=NULL,code,chars;
    BOOL ok=FALSE;
    if(swprintf_s(stem,ARRAYSIZE(stem),L"NATIVE-GUI-%lu",GetCurrentProcessId())<0 ||
       swprintf_s(name,ARRAYSIZE(name),L"Local\\%ls-ready",stem)<0)return FALSE;
    ready=CreateEventW(NULL,TRUE,FALSE,name);
    if(!ready || GetLastError()==ERROR_ALREADY_EXISTS)goto cleanup;
    if(swprintf_s(name,ARRAYSIZE(name),L"Local\\%ls-release",stem)<0)goto cleanup;
    release=CreateEventW(NULL,TRUE,FALSE,name);
    if(!release || GetLastError()==ERROR_ALREADY_EXISTS)goto cleanup;
    if(swprintf_s(name,ARRAYSIZE(name),L"Local\\%ls-target",stem)<0)goto cleanup;
    map=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,sizeof(*pid),name);
    if(!map || GetLastError()==ERROR_ALREADY_EXISTS)goto cleanup;
    pid=MapViewOfFile(map,FILE_MAP_READ,0,0,sizeof(*pid));
    if(!pid)goto cleanup;
    for(unsigned iteration=0;iteration<2;++iteration){
        if(!ResetEvent(ready) || !ResetEvent(release) ||
           swprintf_s(line,ARRAYSIZE(line),L"\"%ls\" --id=%lu \"%ls\" %ls",launcher,GetCurrentProcessId(),image,stem)<0 ||
           !CreateProcessW(launcher,line,NULL,NULL,FALSE,0,NULL,NULL,&startup,&launch))goto cleanup;
        CloseHandle(launch.hThread);
        if(WaitForSingleObject(ready,10000)!=WAIT_OBJECT_0 ||
           WaitForSingleObject(launch.hProcess,10000)!=WAIT_OBJECT_0 ||
           !GetExitCodeProcess(launch.hProcess,&code) || code)goto cleanup;
        target=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,*pid);
        chars=ARRAYSIZE(actual);
        if(!target || !QueryFullProcessImageNameW(target,0,actual,&chars) || _wcsicmp(actual,image) ||
           !carrier_has_ended(target,*pid))goto cleanup;
        if(!iteration){
            WCHAR monitor[MAX_PATH];
            CloseHandle(launch.hProcess);
            launch.hProcess=NULL;
            if(compat_base_image_path("monitor-rpc-test.exe",monitor) ||
               swprintf_s(line,ARRAYSIZE(line),L"\"%ls\" --check-gui %lu --id=%lu",monitor,*pid,GetCurrentProcessId())<0 ||
               !CreateProcessW(monitor,line,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&launch))goto cleanup;
            CloseHandle(launch.hThread);
            if(WaitForSingleObject(launch.hProcess,18000)!=WAIT_OBJECT_0 ||
               !GetExitCodeProcess(launch.hProcess,&code) || code)goto cleanup;
        }
        if(WaitForSingleObject(target,full && !iteration?11000:0)!=WAIT_TIMEOUT ||
           !SetEvent(release) || WaitForSingleObject(target,10000)!=WAIT_OBJECT_0 ||
           !GetExitCodeProcess(target,&code) || code!=37)goto cleanup;
        CloseHandle(target);target=NULL;
        CloseHandle(launch.hProcess);launch.hProcess=NULL;
    }
    ok=TRUE;
cleanup:
    if(release)SetEvent(release);
    if(target)CloseHandle(target);
    if(launch.hProcess)CloseHandle(launch.hProcess);
    if(pid)UnmapViewOfFile(pid);
    if(map)CloseHandle(map);
    if(release)CloseHandle(release);
    if(ready)CloseHandle(ready);
    return ok;
}

static int run_survival_control(PCWSTR option)
{
    WCHAR image[MAX_PATH],launcher[MAX_PATH];
    BOOL full=!wcscmp(option,L"--survival-full");
    const char *marker;
    HANDLE output;
    DWORD written,bytes;
    if(!GetModuleFileNameW(NULL,image,ARRAYSIZE(image)))return 106;
    if(compat_base_image_path("run16.exe",launcher) || !observe_gui_survival(image,launcher,full))return 107;
    marker=full?
        "PASS GUI-READONLY\r\nPASS GUI-SURVIVAL-EXIT-37\r\nPASS GUI-RESIDENCY-True\r\n":
        "PASS GUI-READONLY\r\nPASS GUI-SURVIVAL-EXIT-37\r\nPASS GUI-RESIDENCY-False\r\n";
    if(!AttachConsole(ATTACH_PARENT_PROCESS) && GetLastError()!=ERROR_ACCESS_DENIED)return 108;
    output=GetStdHandle(STD_OUTPUT_HANDLE);
    bytes=(DWORD)strlen(marker);
    return WriteFile(output,marker,bytes,&written,NULL) && written==bytes ? 0 : 109;
}

static int run_probe(PWSTR command)
{
    if(command && (!wcscmp(command,L"--survival") || !wcscmp(command,L"--survival-full")))return run_survival_control(command);
    if(command && !wcsncmp(command,L"--mark ",7)) {
        static const char marker[]="S9-GUI-TARGET-EXECUTED";
        HANDLE file=CreateFileW(command+7,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        DWORD written=0;BOOL ok;
        if(file==INVALID_HANDLE_VALUE)return 101;
        ok=WriteFile(file,marker,sizeof(marker)-1,&written,NULL) && written==sizeof(marker)-1;
        CloseHandle(file);return ok ? 37 : 102;
    }
    if(command && !lstrcmpW(command,L"--spawn-text")) {
        WCHAR image[MAX_PATH],line[MAX_PATH+100];
        STARTUPINFOW startup={.cb=sizeof(startup),.dwFlags=STARTF_USESHOWWINDOW,.wShowWindow=SW_HIDE};PROCESS_INFORMATION process={0};
        DWORD code=0;BOOL completed;
        if(compat_base_image_path("run16.exe",image))return 96;
        if(swprintf_s(line,ARRAYSIZE(line),L"\"%ls\" cmd /d /c exit /b 29",image)<0)return 98;
        if(!CreateProcessW(NULL,line,NULL,NULL,FALSE,0,NULL,NULL,&startup,&process))return 99;
        CloseHandle(process.hThread);
        completed=WaitForSingleObject(process.hProcess,10000)==WAIT_OBJECT_0 &&
            GetExitCodeProcess(process.hProcess,&code) && code==29;
        CloseHandle(process.hProcess);
        return completed ? 37 : 100;
    }
    if(command && *command) {
        WCHAR name[256];HANDLE ready,release;DWORD wait;
        if(swprintf_s(name,ARRAYSIZE(name),L"Local\\%ls-ready",command)<0)return 91;
        ready=OpenEventW(EVENT_MODIFY_STATE,FALSE,name);
        if(swprintf_s(name,ARRAYSIZE(name),L"Local\\%ls-release",command)<0){if(ready)CloseHandle(ready);return 92;}
        release=OpenEventW(SYNCHRONIZE,FALSE,name);
        if(!ready || !release){if(ready)CloseHandle(ready);if(release)CloseHandle(release);return 93;}
        if(!publish_target(command) || !SetEvent(ready)){CloseHandle(ready);CloseHandle(release);return 94;}
        wait=WaitForSingleObject(release,30000);
        CloseHandle(ready);CloseHandle(release);
        if(wait!=WAIT_OBJECT_0)return 95;
    }
    return 37;
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR command,int show)
{
    WNDCLASSEXW type={sizeof(type)};HWND window;int result;
    (void)previous;(void)show;
    type.hInstance=instance;type.lpfnWndProc=DefWindowProcW;
    type.lpszClassName=L"S9NativeGuiProbe";
    if(!RegisterClassExW(&type))return 103;
    window=CreateWindowExW(0,type.lpszClassName,L"S9 native GUI target",
        WS_OVERLAPPEDWINDOW,0,0,160,80,NULL,NULL,instance,NULL);
    if(!window)return 104;
    result=run_probe(command);
    if(!DestroyWindow(window))return 105;
    return result;
}
