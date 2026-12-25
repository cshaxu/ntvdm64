#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "common/native-hook/context_interface.h"
static DWORD common_native_hook_test_packet(BYTE *data,DWORD machine)
{
    common_protocol_native_hook_packet *h=(common_protocol_native_hook_packet *)data;
    static const WCHAR a[]=L"C:\\run16.exe",b[]=L"C:\\nthook32.dll",c[]=L"C:\\nthook64.dll";
    ZeroMemory(h,sizeof(*h));
    h->run16_id=MAXDWORD;h->version=COMMON_PROTOCOL_NATIVE_HOOK_VERSION;h->mode=COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER;h->machine=machine;
    memcpy(h->paths,a,sizeof(a));
    memcpy(h->paths+ARRAYSIZE(a),b,sizeof(b));
    memcpy(h->paths+ARRAYSIZE(a)+ARRAYSIZE(b),c,sizeof(c));
    h->bytes=COMMON_PROTOCOL_NATIVE_HOOK_HEADER+sizeof(a)+sizeof(b)+sizeof(c);
    return h->bytes;
}
int main(void)
{
    common_protocol_native_hook_packet fixture;BYTE *data=(BYTE *)&fixture;common_native_hook_context result;
    DWORD machine=sizeof(void*)==8?IMAGE_FILE_MACHINE_AMD64:IMAGE_FILE_MACHINE_I386;
    for(unsigned mutation=0;mutation<15;++mutation) {
        DWORD bytes=common_native_hook_test_packet(data,machine);common_protocol_native_hook_packet *h=(common_protocol_native_hook_packet *)data;
        switch(mutation) {
        case 12:h->bytes=++bytes;break;
        case 13:bytes+=sizeof(WCHAR);h->bytes=bytes;break;
        case 14:bytes=h->bytes=COMMON_PROTOCOL_NATIVE_HOOK_HEADER;break;
        case 11:h->reserved=1;break;case 1:++h->version;break;case 2:h->mode=99;break;case 3:h->flags=1;break;
        case 4:h->frontend=1;break;case 5:h->paths[1]=0;break;
        case 6:h->bytes=MAXDWORD;break;case 7:data[bytes-2]=1;break;
        case 8:bytes=COMMON_PROTOCOL_NATIVE_HOOK_HEADER-1;break;
        case 9:h->flags=COMMON_PROTOCOL_NATIVE_HOOK_SEPARATE_WOW;h->mode=COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT;break;
        case 10:h->machine=machine==IMAGE_FILE_MACHINE_I386?IMAGE_FILE_MACHINE_AMD64:IMAGE_FILE_MACHINE_I386;break;
        }
        DWORD error=common_native_hook_context_parse(&result,data,bytes,machine);
        if((mutation==0 && (error || result.run16_id!=MAXDWORD || wcscmp(result.launcher,L"C:\\run16.exe"))) || (mutation && error!=ERROR_INVALID_DATA)) {
            fprintf(stderr,"packet mutation %u returned %lu\n",mutation,error);return 1;
        }
    }
    {
        const DWORD flags[]={COMMON_PROTOCOL_NATIVE_HOOK_FORCE_DOS,COMMON_PROTOCOL_NATIVE_HOOK_SEPARATE_WOW,COMMON_PROTOCOL_NATIVE_HOOK_CREATION_FLAGS};
        for(unsigned i=0;i<ARRAYSIZE(flags);++i) {
            DWORD bytes=common_native_hook_test_packet(data,machine);common_protocol_native_hook_packet *h=(common_protocol_native_hook_packet *)data;
            h->flags=flags[i];
            if(common_native_hook_context_parse(&result,data,bytes,machine) || result.creation_flags!=flags[i])return 2;
            h->mode=COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT;
            if(common_native_hook_context_parse(&result,data,bytes,machine)!=ERROR_INVALID_DATA)return 3;
        }
    }
    printf("CONTEXT_PACKET_PASS bits=%u valid=4 rejected=17\n",(unsigned)(sizeof(void*)*8));return 0;
}
