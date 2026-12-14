#include <windows.h>
#include "compat/include/guest_environment.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} } while(0)

int main(int argc, char **argv)
{
    static const char input[]="PATH=C:\\Windows\0SYSTEMROOT=C:\\Windows\0";
    static const char host[]="C:\\fixture-host";
    char short_root[MAX_PATH],after[MAX_PATH];
    char expected[MAX_PATH+32],*block,*original;
    DWORD length;
    WORD bytes, projected;
    CHECK(argc==2);
    length=GetShortPathNameA(argv[1],short_root,sizeof(short_root));
    CHECK(length && length<sizeof(short_root));
    while(*short_root && short_root[strlen(short_root)-1]=='\\')short_root[strlen(short_root)-1]=0;
    CHECK(SetEnvironmentVariableA("SYSTEMROOT",host));
    bytes=sizeof(input);block=malloc(bytes);CHECK(block);
    memcpy(block,input,bytes);
    CHECK(mvdm_softpc_project_wow_initial_environment(&block,&bytes,0));
    CHECK(!strcmp(block,"PATH=C:\\Windows"));
    CHECK(sprintf_s(expected,sizeof(expected),"SYSTEMROOT=%s",short_root)>0);
    CHECK(!strcmp(block+strlen(block)+1,expected));
    CHECK(bytes==strlen("PATH=C:\\Windows")+1+strlen(expected)+2);
    CHECK(block[bytes-1]==0 && block[bytes-2]==0);
    projected=bytes;
    /* The replacement is CRT-owned, as cmdmisc's original free requires. */
    free(block);
    CHECK(GetEnvironmentVariableA("SYSTEMROOT",after,sizeof(after))==sizeof(host)-1u);
    CHECK(!strcmp(host,after));
    bytes=sizeof(input);block=malloc(bytes);CHECK(block);original=block;
    memcpy(block,input,bytes);
    CHECK(!mvdm_softpc_project_wow_initial_environment(&block,NULL,0));
    CHECK(GetLastError()==ERROR_INVALID_PARAMETER && block==original);
    CHECK(!mvdm_softpc_project_wow_initial_environment(&block,&bytes,(WORD)(0x8000u-projected)));
    CHECK(GetLastError()==ERROR_BUFFER_OVERFLOW && block==original && bytes==sizeof(input));
    CHECK(!memcmp(block,input,sizeof(input)));
    CHECK(mvdm_softpc_project_wow_initial_environment(&block,&bytes,(WORD)(0x7fffu-projected)));
    CHECK(bytes==projected && !strcmp(block+strlen(block)+1,expected));
    free(block);
    bytes=sizeof(input);block=malloc(bytes);CHECK(block);original=block;
    memcpy(block,input,bytes);
    --bytes;
    CHECK(!mvdm_softpc_project_wow_initial_environment(&block,&bytes,0));
    CHECK(GetLastError()==ERROR_INVALID_PARAMETER && block==original);
    CHECK(!memcmp(block,input,sizeof(input)));
    free(block);
    puts("WOW-BOOT-ENVIRONMENT-PASS");
    return 0;
}
