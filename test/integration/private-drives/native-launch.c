#define WIN32_LEAN_AND_MEAN
#include <windows.h>
int main(void)
{
    static const char marker[]="NATIVE-CWD-OK\r\n";
    DWORD written=0;
    HANDLE file=CreateFileA("HOST.OK",GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return 80;
    if(!WriteFile(file,marker,sizeof(marker)-1,&written,NULL) || written!=sizeof(marker)-1){
        CloseHandle(file);return 81;
    }
    CloseHandle(file);return 42;
}
