#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <wchar.h>
int wmain(int argc,wchar_t **argv)
{
    FILE *out=NULL;
    ULONGLONG deadline=GetTickCount64()+45000;
    if(argc!=3 || _wfopen_s(&out,argv[2],L"w"))return 2;
    fprintf(out,"ready=1\n");fflush(out);
    while(GetTickCount64()<deadline) {
        HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
        PROCESSENTRY32W entry={sizeof(entry)};
        if(snapshot!=INVALID_HANDLE_VALUE) {
            if(Process32FirstW(snapshot,&entry))do {
                HANDLE process;
                WCHAR path[32768];DWORD length=32768,code;
                if(_wcsicmp(entry.szExeFile,L"ntvdm.exe"))continue;
                process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,entry.th32ProcessID);
                if(!process)continue;
                if(QueryFullProcessImageNameW(process,0,path,&length) && !_wcsicmp(path,argv[1])) {
                    fprintf(out,"pid=%lu\nimage=%ls\n",entry.th32ProcessID,path);fflush(out);
                    CloseHandle(snapshot);
                    if(WaitForSingleObject(process,45000)!=WAIT_OBJECT_0){CloseHandle(process);fclose(out);return 3;}
                    if(!GetExitCodeProcess(process,&code)){CloseHandle(process);fclose(out);return 4;}
                    fprintf(out,"worker-exit=%08lx\n",code);CloseHandle(process);fclose(out);return 0;
                }
                CloseHandle(process);
            }while(Process32NextW(snapshot,&entry));
            CloseHandle(snapshot);
        }
        Sleep(5);
    }
    fprintf(out,"worker-not-observed=1\n");fclose(out);return 5;
}
