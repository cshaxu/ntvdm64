#include "compat/command/mvdm_command_launch_interface.h"
#include "compat/command/mvdm_command_text_interface.h"
#include "compat/command/mvdm_command_native_child_interface.h"
#include "compat/command/command_services_interface.h"
#include "compat/include/guest_fs.h"
#include <stdio.h>
#include <string.h>

static char compat_command_test_observed[32768];
static unsigned compat_command_test_prepares;
static int compat_command_test_direct_image;
static char compat_command_test_expected_image[32768];
static BOOL compat_command_test_same_directory(const char *first,const char *second)
{
    HANDLE a=CreateFileA(first,0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,
        OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
    HANDLE b=CreateFileA(second,0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,
        OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
    BY_HANDLE_FILE_INFORMATION ai,bi;
    BOOL same=a!=INVALID_HANDLE_VALUE && b!=INVALID_HANDLE_VALUE &&
        GetFileInformationByHandle(a,&ai) && GetFileInformationByHandle(b,&bi) &&
        ai.dwVolumeSerialNumber==bi.dwVolumeSerialNumber &&
        ai.nFileIndexHigh==bi.nFileIndexHigh && ai.nFileIndexLow==bi.nFileIndexLow;
    if(a!=INVALID_HANDLE_VALUE)CloseHandle(a);
    if(b!=INVALID_HANDLE_VALUE)CloseHandle(b);
    return same;
}
static DWORD compat_command_test_reject(void *unused,compat_guest_fs_drives **output)
{ (void)unused; *output=NULL; return ERROR_ACCESS_DENIED; }
static BOOL compat_command_test_transform(char *input, struct _STRING *output)
{
    UNICODE_STRING text;
    static WCHAR block[]=L"A=1\0";
    (void)input;
    text.Buffer=block;text.Length=sizeof(block);text.MaximumLength=sizeof(block);
    return NT_SUCCESS(RtlUnicodeStringToAnsiString(output,&text,TRUE));
}
const compat_command_services *compat_command_current_services(void)
{
    static compat_command_services services;
    services.transform_environment=compat_command_test_transform;
    return &services;
}
/* Observe the real CPU-admission conversion before the owned launch delegate.
 * No process is launched; this does not claim CreateProcess acceptance. */
DWORD compat_command_launch_prepare(unsigned int service,const char *command,
    const char *environment,size_t bytes,const char *directory,
    const HANDLE streams[3],compat_command_launch **out)
{
    (void)service;(void)environment;(void)bytes;(void)streams;
    if(compat_command_test_direct_image){
        const char *end;
        char image[32768];
        size_t length;
        if(command[0]!='"' || !(end=strchr(command+1,'"')) || strcmp(end,"\" /keep C:\\DATA"))return ERROR_INVALID_DATA;
        length=(size_t)(end-command-1);
        if(length>=sizeof(image))return ERROR_FILENAME_EXCED_RANGE;
        memcpy(image,command+1,length);image[length]=0;
        if(!compat_command_test_same_directory(image,compat_command_test_expected_image))return ERROR_INVALID_DATA;
    }else if(strcmp(command,"echo unchanged"))return ERROR_INVALID_DATA;
    ++compat_command_test_prepares;
    strcpy_s(compat_command_test_observed,sizeof(compat_command_test_observed),directory);
    *out=(compat_command_launch *)(ULONG_PTR)1;
    return ERROR_SUCCESS;
}
int main(int argc,char **argv)
{
    WCHAR ini[32768];compat_guest_fs_drives *map=NULL;
    compat_command_capture_view view={0};compat_command_launch *request=NULL;
    HANDLE defaults[3]={(HANDLE)11,(HANDLE)12,(HANDLE)13};
    DWORD error;
    if(argc!=3 && argc!=4)return 64;
    if(!strcmp(argv[1],"--child")){
        char cwd[32768];
        return !GetCurrentDirectoryA(sizeof(cwd),cwd) || !compat_command_test_same_directory(cwd,argv[2]);
    }
    if(!MultiByteToWideChar(CP_ACP,0,argv[1],-1,ini,32768))return 65;
    error=compat_guest_fs_drives_open(ini,&map);
    if(error){printf("map-error=%lu\n",error);return 66;}
    compat_guest_fs_bind(map);
    if(argc==4 && !strcmp(argv[3],"reject"))compat_guest_fs_select_provider(compat_command_test_reject,NULL);
    if(argc==4 && (!strcmp(argv[3],"lossy-directory") || !strcmp(argv[3],"lossy-image"))){
        WCHAR host[MAX_PATH];
        char output[2*MAX_PATH]={0};
        if(!strcmp(argv[3],"lossy-directory")){
            if(!compat_guest_fs_path_pair(L"C:\\WORK",NULL,host))return 1;
            error=compat_guest_fs_host_ansi(host,output,sizeof(output))?0:GetLastError();
        }else error=compat_guest_fs_map_command("C:\\APP.EXE","",CP_ACP,output,sizeof(output));
        printf("lossy-name error=%lu empty=%d\n",error,!*output);
        compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(map);
        return error==ERROR_NO_UNICODE_TRANSLATION && !*output ? 0 : 1;
    }
    view.command="echo unchanged";view.directory="C:\\WORK";
    if(argc==4 && !strcmp(argv[3],"missing"))view.directory="C:\\absent";
    view.environment="A=1\0";view.environment_bytes=5;
    view.service=COMPAT_COMMAND_SERVICE_EXECUTE;
    if(argc==4 && (!strcmp(argv[3],"direct") || !strcmp(argv[3],"direct-path") || !strcmp(argv[3],"direct-missing"))){
        compat_command_test_direct_image=1;
        sprintf_s(compat_command_test_expected_image,sizeof(compat_command_test_expected_image),"%s\\..\\APP.EXE",argv[2]);
        view.command=!strcmp(argv[3],"direct-missing") ? "C:\\MISSING.EXE /keep C:\\DATA" :
            !strcmp(argv[3],"direct-path") ? "APP /keep C:\\DATA" : "\"C:\\APP.EXE\" /keep C:\\DATA";
        view.environment="PATH=C:\\\0";view.environment_bytes=(uint32_t)strlen(view.environment)+2;
        view.service=COMPAT_COMMAND_SERVICE_NONE;
    }
    view.standard_handles[0]=view.standard_handles[1]=view.standard_handles[2]=UINT32_MAX;
    error=compat_vm_command_launch_prepare_guest(&view,defaults,&request);
    printf("error=%lu prepares=%u observed=%s expected=%s\n",error,compat_command_test_prepares,compat_command_test_observed,argv[2]);
    compat_guest_fs_select_provider(NULL,NULL);
    compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(map);
    if(argc==4 && (!strcmp(argv[3],"spawn") || !strcmp(argv[3],"cmd"))){
        char image[MAX_PATH],command[32768];
        STARTUPINFOA startup={sizeof(startup)};PROCESS_INFORMATION child={0};
        DWORD result=1;
        if(error || compat_command_test_prepares!=1 || !request)return 1;
        if(!GetModuleFileNameA(NULL,image,sizeof(image)))return 70;
        sprintf_s(command,sizeof(command),"\"%s\" --child \"%s\"",image,argv[2]);
        if(!strcmp(argv[3],"cmd")){
            char helper[MAX_PATH];
            strcpy_s(helper,sizeof(helper),image);
            if(!GetEnvironmentVariableA("COMSPEC",image,sizeof(image)))return 73;
            sprintf_s(command,sizeof(command),"\"%s\" /d /s /c \"\"%s\" --child \"%s\"\"",image,helper,argv[2]);
        }
        if(!CreateProcessA(image,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,
            compat_command_test_observed,&startup,&child)){printf("create-error=%lu\n",GetLastError());return 71;}
        CloseHandle(child.hThread);
        if(WaitForSingleObject(child.hProcess,10000)!=WAIT_OBJECT_0){
            TerminateProcess(child.hProcess,72);WaitForSingleObject(child.hProcess,10000);
        }else GetExitCodeProcess(child.hProcess,&result);
        printf("child-pid=%lu child-directory-exit=%lu\n",child.dwProcessId,result);
        CloseHandle(child.hProcess);return result ? 1 : 0;
    }
    if(argc==4 && strcmp(argv[3],"direct") && strcmp(argv[3],"direct-path")){
        if(!strcmp(argv[3],"direct-missing") && error!=ERROR_FILE_NOT_FOUND)return 1;
        if(!strcmp(argv[3],"missing") && error!=ERROR_FILE_NOT_FOUND &&
            error!=ERROR_PATH_NOT_FOUND)return 1;
        if(!strcmp(argv[3],"reject") && error!=ERROR_ACCESS_DENIED)return 1;
        return error && !compat_command_test_prepares && !request ? 0 : 1;
    }
    return error || compat_command_test_prepares!=1 || (strcmp(compat_command_test_observed,argv[2]) && !compat_command_test_same_directory(compat_command_test_observed,argv[2])) ? 1 : 0;
}
