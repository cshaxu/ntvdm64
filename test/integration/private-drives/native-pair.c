#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
static int marker(const char *name,char role)
{
    DWORD written;
    HANDLE file=CreateFileA(name,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return 0;
    if(!WriteFile(file,&role,1,&written,NULL) || written!=1){CloseHandle(file);return 0;}
    return CloseHandle(file);
}
int main(int argc,char **argv)
{
    char role=0;DWORD read;ULONGLONG deadline;
    HANDLE file;
    if(argc!=2 || (argv[1][0]!='A' && argv[1][0]!='B') || argv[1][1])return 80;
    file=CreateFileA("OWN.TXT",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return 81;
    if(!ReadFile(file,&role,1,&read,NULL) || read!=1){CloseHandle(file);return 82;}
    CloseHandle(file);
    if(role!=argv[1][0] || !marker("HOST.RUN",role))return 83;
    deadline=GetTickCount64()+90000;
    while(GetFileAttributesA("HOST.GO")==INVALID_FILE_ATTRIBUTES){
        if(GetTickCount64()>=deadline)return 84;
        Sleep(20);
    }
    if(!marker("HOST.END",role))return 85;
    return 42;
}
