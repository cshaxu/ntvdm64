/* Exercise the actual product provider object, not a substitute transport. */
#include <windows.h>
#include <stdio.h>
#include <lm.h>
#include <string.h>
DWORD __cdecl RxpTransactSmb(void *,void *,void *,DWORD,void *,DWORD,void *,DWORD,void *,DWORD *,BOOL);
DWORD __cdecl RxNetUserPasswordSet(void *,void *,void *,void *);
DWORD __cdecl GetLanmanSessionKey(void *,void *);

static int compat_redirector_test_native_enum_status(void)
{
    LPBYTE native=NULL;
    DWORD read=0,total=0;
    ULONGLONG start=GetTickCount64();
    DWORD status=NetServerEnum(NULL,100,&native,1024,&read,&total,SV_TYPE_ALL,NULL,NULL);
    printf("LOCAL_ENUM_MS=%llu\n",GetTickCount64()-start);
    if(native)NetApiBufferFree(native);
    printf("LOCAL_ENUM_STATUS=%lu\n",status);
    return 0;
}

int main(int argc, char **argv)
{
    BYTE send[64],parameters[64],data[64],key[16];
    if(argc==2 && !strcmp(argv[1],"--native-enum"))return compat_redirector_test_native_enum_status();
    if(argc!=1)return 8;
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
