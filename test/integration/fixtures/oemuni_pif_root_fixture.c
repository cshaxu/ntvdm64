/* Original PIF parser plus real session/root provider; no host-root substitute. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <pif.h>
#include "nt_pif.h"
#include "ntvdm-exe/session/session.h"
#include "../../../src/compat/worker/mvdm_softpc_firmware_interface.h"
ULONG DosSessionId;
BOOL bPifFastPaste;
PIF_DATA pfdata;
int RcMessageBox(UINT id,CHAR *a,CHAR *b,DWORD flags)
{(void)id;(void)a;(void)b;(void)flags;ExitProcess(99);return 0;}
#define CHECK(x) do {if(!(x)){printf("PIF_ROOT_FAIL line=%d error=%lu\n",__LINE__,GetLastError());return 1;}}while(0)
int main(int argc, char **argv)
{
    ntvdm_exe_session instance; char temp[MAX_PATH],root[MAX_PATH],path[MAX_PATH],copy[MAX_PATH],short_buffer[2];
    PIFOLD286STR standard;PIFEXTHEADER header;PIF_DATA data;HANDLE file;DWORD written;

    if (argc == 1) {
        char image[MAX_PATH], directory[MAX_PATH], child[MAX_PATH], command[MAX_PATH+8];
        STARTUPINFOA startup = {sizeof(startup)};
        PROCESS_INFORMATION process;
        DWORD result;
        CHECK(GetTempPathA(MAX_PATH,temp));CHECK(GetTempFileNameA(temp,"pfr",0,root));
        CHECK(DeleteFileA(root)&&CreateDirectoryA(root,NULL));
        CHECK(sprintf_s(directory,sizeof(directory),"%s\\system32",root)>0);
        CHECK(CreateDirectoryA(directory,NULL));
        CHECK(sprintf_s(child,sizeof(child),"%s\\probe.exe",directory)>0);
        CHECK(GetModuleFileNameA(NULL,image,sizeof(image)));
        CHECK(CopyFileA(image,child,TRUE));
        CHECK(sprintf_s(command,sizeof(command),"\"%s\" child",child)>0);
        CHECK(CreateProcessA(child,command,NULL,NULL,FALSE,0,NULL,NULL,&startup,&process));
        CHECK(WaitForSingleObject(process.hProcess,30000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeProcess(process.hProcess,&result));
        CloseHandle(process.hThread);CloseHandle(process.hProcess);
        CHECK(DeleteFileA(child)&&RemoveDirectoryA(directory)&&RemoveDirectoryA(root));
        return (int)result;
    }
    CHECK(argc==2 && !strcmp(argv[1],"child"));
    CHECK(compat_guest_fs_system_root_a(root,sizeof(root))==0);

    CHECK(sprintf_s(path,sizeof(path),"%s\\_default.pif",root)>0);
    memset(&standard,0,sizeof(standard));memset(&header,0,sizeof(header));header.extnxthdrfloff=LASTHEADER;
    file=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_TEMPORARY,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    CHECK(WriteFile(file,&standard,sizeof(standard),&written,NULL)&&written==sizeof(standard));
    CHECK(WriteFile(file,&header,sizeof(header),&written,NULL)&&written==sizeof(header));CHECK(CloseHandle(file));
    ntvdm_exe_session_initialize(&instance,1);
    CHECK(ntvdm_exe_session_set_mvdm_system_root(&instance,root)&&ntvdm_exe_session_activate(&instance)&&ntvdm_exe_session_thread_bind(&instance));
    CHECK(NtvdmGetWindowsDirectoryA(copy,sizeof(copy))==strlen(root)&&!strcmp(copy,root));
    CHECK(NtvdmGetWindowsDirectoryA(short_buffer,sizeof(short_buffer))==strlen(root)+1&&short_buffer[0]==0);
    memset(&data,0,sizeof(data));CHECK(GetPIFData(&data,""));
    CHECK(data.xmsdes==DEFAULTXMSLMT&&data.emsdes==DEFAULTEMSLMT);
    CHECK(DeleteFileA(path));data.xmsdes=123;
    CHECK(!GetPIFData(&data,"")&&data.xmsdes==DEFAULTXMSLMT);
    /* Default CONFIG/AUTOEXEC use the selected installation, even when the
     * file is absent: original consumers own the resulting open failure. */
    {
        char config[MAX_PATH+12], expected[MAX_PATH+12], directory[MAX_PATH];
        CHECK(sprintf_s(directory,sizeof(directory),"%s\\system32",root)>0);
        CHECK(GetFileAttributesA(directory)!=INVALID_FILE_ATTRIBUTES);
        CHECK(sprintf_s(expected,sizeof(expected),"%s\\config.nt",directory)>0);
        GetPIFConfigFiles(TRUE,config);CHECK(!strcmp(config,expected));
        CHECK(GetFileAttributesA(config)==INVALID_FILE_ATTRIBUTES);
        CHECK(sprintf_s(expected,sizeof(expected),"%s\\autoexec.nt",directory)>0);
        GetPIFConfigFiles(FALSE,config);CHECK(!strcmp(config,expected));
        CHECK(GetFileAttributesA(config)==INVALID_FILE_ATTRIBUTES);

    }
    CHECK(session_thread_unbind(&instance)&&ntvdm_exe_session_dispose_with_reason(&instance,NULL,NULL));
    puts("PIF_REAL_SESSION_DEFAULT_ROOT_PRESENT_ABSENT_OK");return 0;
}
