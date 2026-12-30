#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
/* Characterize the installed Windows API, without importing an implementation.
 * All files and process-local cwd changes belong to the supplied fresh root. */
static void observe(PCWSTR label,PCWSTR list,PCWSTR name,PCWSTR ext){
    WCHAR output[2048];DWORD n,error;
    SetLastError(0);n=SearchPathW(list,name,ext,2048,output,NULL);error=GetLastError();
    wprintf(L"%ls n=%lu error=%lu path=%ls\n",label,n,error,n?output:L"-");
}
static BOOL default_order(PCWSTR root,DWORD mode,PCWSTR expected){
    WCHAR path[2048],output[2048],want[2048];DWORD n;
    swprintf_s(path,2048,L"%ls\\one",root);
    swprintf_s(want,2048,L"%ls\\%ls",root,expected);
    if(!SetEnvironmentVariableW(L"PATH",path) || !SetSearchPathMode(mode))return FALSE;
    n=SearchPathW(NULL,L"default-probe",L".exe",2048,output,NULL);
    wprintf(L"default-mode=%lu n=%lu path=%ls\n",mode,n,n?output:L"-");
    return n && !_wcsicmp(output,want);
}
int wmain(int argc,wchar_t **argv){
    WCHAR before[2048],absolute[2048],drive_relative[2048];HANDLE f;
    if(argc!=2 || !GetCurrentDirectoryW(2048,before) || !SetCurrentDirectoryW(argv[1]))return 64;
    if(!CreateDirectoryW(L"one",NULL) || !CreateDirectoryW(L"directory.exe",NULL))return 65;
    f=CreateFileW(L"one\\tool.exe",GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return 66;CloseHandle(f);
    f=CreateFileW(L"local.exe",GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return 67;CloseHandle(f);
    observe(L"empty",L"",L"local.exe",NULL);
    observe(L"leading-empty",L";absent",L"local.exe",NULL);
    observe(L"middle-empty",L"absent;;one",L"local.exe",NULL);
    observe(L"trailing-empty",L"absent;",L"local.exe",NULL);
    observe(L"quoted",L"\"one\"",L"tool.exe",NULL);
    observe(L"invalid-then-valid",L"\"one\";one",L"tool.exe",NULL);
    observe(L"relative",L"one",L"tool",L".exe");
    observe(L"qualified",L"absent",L"one\\tool",L".exe");
    observe(L"qualified-with-suffix",L"absent",L"one\\tool.exe",NULL);
    observe(L"qualified-dot-list",L".",L"one\\tool",L".exe");
    swprintf_s(absolute,2048,L"%ls\\one\\tool",argv[1]);
    observe(L"absolute",L"absent",absolute,L".exe");
    swprintf_s(drive_relative,2048,L"%lc:one\\tool",argv[1][0]);
    observe(L"drive-relative",L"absent",drive_relative,L".exe");
    observe(L"directory",L".",L"directory.exe",NULL);
    observe(L"dot-in-parent",L".",L".\\one\\tool",L".exe");
    /* Process-owned mode/PATH; neither survives this observation process. */
    f=CreateFileW(L"default-probe.exe",GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return 69;CloseHandle(f);
    f=CreateFileW(L"one\\default-probe.exe",GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return 70;CloseHandle(f);
    if(!default_order(argv[1],BASE_SEARCH_PATH_DISABLE_SAFE_SEARCHMODE,L"default-probe.exe"))return 71;
    if(!default_order(argv[1],BASE_SEARCH_PATH_ENABLE_SAFE_SEARCHMODE,L"default-probe.exe"))return 72;
    /* An empty data sentinel, never loaded or executed. The system copy is
     * observed by pathname only; no write to the system directory. */
    f=CreateFileW(L"kernel32.dll",GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return 73;CloseHandle(f);
    if(!SetSearchPathMode(BASE_SEARCH_PATH_DISABLE_SAFE_SEARCHMODE))return 74;
    observe(L"default-unsafe-system-duplicate",NULL,L"kernel32.dll",NULL);
    if(!SetSearchPathMode(BASE_SEARCH_PATH_ENABLE_SAFE_SEARCHMODE))return 75;
    observe(L"default-safe-system-duplicate",NULL,L"kernel32.dll",NULL);
    return SetCurrentDirectoryW(before)?0:68;
}
