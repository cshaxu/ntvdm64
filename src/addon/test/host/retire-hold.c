#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int main(int argc,char **argv)
{
    HANDLE file;
    DWORD written;
    BOOL ready;
    if(argc!=2)return 64;
    file=CreateFileA(argv[1],GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return 65;
    ready=WriteFile(file,"READY\r\n",7,&written,NULL) && written==7;
    CloseHandle(file);
    if(!ready)return 66;
    /* The guest VM retirement must cancel this live native process. */
    Sleep(INFINITE);
    return 67;
}
