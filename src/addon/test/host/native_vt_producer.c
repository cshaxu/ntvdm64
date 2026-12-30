/* Standalone Console writer at both widths. */
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static const char *sequences[]={
    "\x1b[31;44mA\x1b[92;105mB\x1b[0mC",
    "\x1b[38;5;196;48;5;21mA\x1b[38;5;123;48;5;234mB\x1b[0mC",
    "\x1b[38;2;123;45;67;48;2;23;145;210mA\x1b[38;2;10;200;90;48;2;190;30;160mB\x1b[0mC",
    "\x1b[31;44mA\x1b[39;49mB\x1b[0mC"
};
static int emit(int index,int split)
{
    const char *s=sequences[index];DWORD n,w;
    HANDLE out=GetStdHandle(STD_OUTPUT_HANDLE);
    if(GetFileType(out)!=FILE_TYPE_CHAR && GetStdHandle(STD_ERROR_HANDLE)!=out)return 11;
    while(*s){n=split?1:(DWORD)strlen(s);if(!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),s,n,&w,NULL)||w!=n)return 10;s+=n;}
    return 0;
}
/* One Console writer per architecture. The observer checks the complete
 * frame following every command, including each fragmented write. */
static int emit_batch(const char *name)
{
    HANDLE ready=OpenEventA(EVENT_MODIFY_STATE,FALSE,name);
    BYTE request;DWORD n;
    if(!ready)return 12;
    while(ReadFile(GetStdHandle(STD_INPUT_HANDLE),&request,1,&n,NULL)){
        if(n!=1 || request>=8 || emit(request/2,request%2) || !SetEvent(ready))return 13;
    }
    DWORD error=GetLastError();
    CloseHandle(ready);
    return error==ERROR_BROKEN_PIPE?0:14;
}
int main(int argc,char **argv)
{
    if(argc==3 && !strcmp(argv[1],"--batch"))return emit_batch(argv[2]);
    if(argc==4 && !strcmp(argv[1],"--emit")){int i=atoi(argv[2]);return i>=0&&i<4?emit(i,atoi(argv[3])):2;}
    return 2;
}
