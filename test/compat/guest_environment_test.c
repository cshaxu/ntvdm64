#include "compat/include/guest_environment.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { \
    fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1; } } while(0)

int main(void)
{
    static const char input[]="PATH=C:\\Windows\0SYSTEMROOT=C:\\Windows\0"
        "WIN16DIR=O:\\package\0systemroot=incorrect\0";
    static const char expected[]="PATH=C:\\Windows\0WIN16DIR=O:\\package\0"
        "SYSTEMROOT=O:\\package\0";
    static const char empty_root[]="SYSTEMROOT=Z:\0";
    static const char missing[]="PATH=C:\\Windows\0";
    static const char trailing[]="A=B\0\0HIDDEN=X\0";
    static const char host_root[]="C:\\fixture-host";
    char preserved[sizeof(input)],host_after[MAX_PATH];
    PSTR projected=NULL;
    DWORD bytes=0;
    CHECK(SetEnvironmentVariableA("SYSTEMROOT",host_root));
    memcpy(preserved,input,sizeof(input));
    CHECK(common_guest_environment_root(input,sizeof(input),"O:\\package",
        &projected,&bytes)==0);
    CHECK(bytes==sizeof(expected));
    CHECK(!memcmp(projected,expected,bytes));
    CHECK(!memcmp(input,preserved,sizeof(input)));
    CHECK(GetEnvironmentVariableA("SYSTEMROOT",host_after,sizeof(host_after))==sizeof(host_root)-1u);
    CHECK(!strcmp(host_root,host_after));
    HeapFree(GetProcessHeap(),0,projected);
    CHECK(common_guest_environment_root("\0",2,"Z:\\",
        &projected,&bytes)==0);
    CHECK(bytes==sizeof(empty_root) && !memcmp(projected,empty_root,bytes));
    HeapFree(GetProcessHeap(),0,projected);
    CHECK(common_guest_environment_root(missing,sizeof(missing),"Z:\\",
        &projected,&bytes)==0);
    CHECK(!strcmp(projected+sizeof(missing)-1u,"SYSTEMROOT=Z:"));
    HeapFree(GetProcessHeap(),0,projected);
    CHECK(common_guest_environment_root(missing,sizeof(missing),"O:\\package",
        &projected,&bytes)==0);
    CHECK(!memcmp(projected,missing,sizeof(missing)-1u));
    CHECK(!strcmp(projected+sizeof(missing)-1u,"SYSTEMROOT=O:\\package"));
    HeapFree(GetProcessHeap(),0,projected);
    CHECK(common_guest_environment_root(input,sizeof(input)-1u,"O:\\package",
        &projected,&bytes)==ERROR_INVALID_PARAMETER);
    CHECK(!projected && !bytes);
    CHECK(common_guest_environment_root(trailing,sizeof(trailing),"O:\\package",
        &projected,&bytes)==ERROR_INVALID_PARAMETER);
    CHECK(!projected && !bytes);
    CHECK(common_guest_environment_root(input,sizeof(input),"",
        &projected,&bytes)==ERROR_INVALID_PARAMETER);
    static char large[MAXWORD];
    memset(large,'x',sizeof(large)-2);
    large[1]='=';
    CHECK(common_guest_environment_root(large,sizeof(large),"C:\\",&projected,&bytes)==ERROR_BUFFER_OVERFLOW);
    CHECK(!projected && !bytes);
    puts("GUEST-ENVIRONMENT-ROOT-PASS");
    return 0;
}
