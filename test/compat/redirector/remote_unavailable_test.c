/* Exercise the actual product provider object, not a substitute transport. */
#include <windows.h>
#include <stdio.h>
#include <lm.h>
#include "compat/xp-abi/netlibnt.h"
#include <string.h>
DWORD __cdecl RxpTransactSmb(void *,void *,void *,DWORD,void *,DWORD,void *,DWORD,void *,DWORD *,BOOL);
DWORD __cdecl RxNetUserPasswordSet(void *,void *,void *,void *);
DWORD __cdecl GetLanmanSessionKey(void *,void *);

static int compat_redirector_test_local_conversion(void)
{
    char name[5]={0,0,0,0,'!'};
    NetpCopyWStrToStr(name,L"DOS");
    if(memcmp(name,"DOS",4) || name[4]!='!')return 7;
    NetpCopyWStrToStr(name,L"");
    if(*name)return 8;
    if(NetpNtStatusToApiStatus(1) || NetpNtStatusToApiStatus((NTSTATUS)0x80000025))return 9;
    if(NetpNtStatusToApiStatus((NTSTATUS)0xc0000023)!=NERR_BufTooSmall)return 10;
    if(NetpNtStatusToApiStatus((NTSTATUS)0xc0000061)!=ERROR_ACCESS_DENIED)return 11;
    if(NetpNtStatusToApiStatus((NTSTATUS)0xc0000034)!=ERROR_FILE_NOT_FOUND)return 12;
    return 0;
}

int main(void)
{
    BYTE send[64],parameters[64],data[64],key[16];
    int error=compat_redirector_test_local_conversion();
    if(error)return error;
    memset(send,0x5a,sizeof(send));memset(parameters,0xa5,sizeof(parameters));
    memset(data,0xa5,sizeof(data));memset(key,0xa5,sizeof(key));
    for(unsigned i=0;i<2;++i) {
        DWORD length=sizeof(data);
        if(RxpTransactSmb(L"\\\\NO-RAP-SERVER",NULL,send,sizeof(send),NULL,0,
            parameters,sizeof(parameters),data,&length,i)!=ERROR_CALL_NOT_IMPLEMENTED ||
            length!=sizeof(data))return 1;
    }
    if(RxNetUserPasswordSet(NULL,NULL,NULL,NULL)!=ERROR_CALL_NOT_IMPLEMENTED)return 2;
    if(GetLanmanSessionKey(NULL,key)!=ERROR_CALL_NOT_IMPLEMENTED)return 3;
    for(unsigned i=0;i<64;++i)if(send[i]!=0x5a || parameters[i]!=0xa5 || data[i]!=0xa5)return 5;
    for(unsigned i=0;i<16;++i)if(key[i]!=0xa5)return 6;
    puts("PASS actual RAP provider objects: expected status and unchanged outputs");
    return 0;
}
