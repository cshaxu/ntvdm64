/* Project-owned native launch packet codec; shared by submitter and NTVWM. */
#include "common/codec/native_launch.h"
#include <string.h>
#include <wchar.h>

/* Include both terminators. The only valid empty block is two NULs. */
static DWORD environment_chars(PCWSTR block,DWORD limit)
{
    DWORD i;
    if(limit<2)return 0;
    if(!*block)return block[1] ? 0 : 2;
    for(i=1;i<limit;++i)
        if(!block[i-1] && !block[i])return i+1;
    return 0;
}

DWORD run16_native_launch_pack(const run16_native_start *start,BYTE **output,DWORD *bytes)
{
    PCWSTR strings[4];
    run16_native_launch_packet header={0};
    DWORD total=sizeof(header);
    DWORD i;
    BYTE *cursor;
    if(!output || !bytes) return ERROR_INVALID_PARAMETER;
    *output=NULL;*bytes=0;
    if(!start || !start->command || !*start->command || !start->directory ||
        !*start->directory || !start->environment || start->console_mask>7) return ERROR_INVALID_PARAMETER;
    strings[0]=start->application ? start->application : L"";
    strings[1]=start->command;strings[2]=start->directory;
    /* An empty input may provide just one readable NUL. */
    strings[3]=*start->environment ? start->environment : L"\0";
    for(i=0;i<3;++i) {
        size_t count=wcsnlen_s(strings[i],32767)+1;
        if(count>32767) return ERROR_FILENAME_EXCED_RANGE;
        header.characters[i]=(uint32_t)count;
        total+=(DWORD)count*sizeof(WCHAR);
    }
    header.characters[3]=environment_chars(strings[3],(NATIVE_LAUNCH_MAX_BYTES-total)/sizeof(WCHAR));
    if(!header.characters[3])return ERROR_BUFFER_OVERFLOW;
    total+=header.characters[3]*sizeof(WCHAR);
    header.console_mask=start->console_mask;
    for(i=0;i<3;++i) header.standard[i]=(uint64_t)(ULONG_PTR)start->standard[i];
    for(i=0;i<2;++i) header.capabilities[i]=(uint64_t)(ULONG_PTR)start->capabilities[i];
    *output=HeapAlloc(GetProcessHeap(),0,total);
    if(!*output) return ERROR_NOT_ENOUGH_MEMORY;
    memcpy(*output,&header,sizeof(header));cursor=*output+sizeof(header);
    for(i=0;i<4;++i) {
        SIZE_T length=(SIZE_T)header.characters[i]*sizeof(WCHAR);
        memcpy(cursor,strings[i],length);
        cursor+=length;
    }
    *bytes=total;
    return ERROR_SUCCESS;
}

DWORD run16_native_launch_unpack(BYTE *payload,DWORD bytes,run16_native_launch_packet *header,WCHAR **strings)
{
    DWORD i,remaining;
    WCHAR *cursor;
    if(!payload || !header || !strings || bytes<sizeof(*header) ||
        bytes>NATIVE_LAUNCH_MAX_BYTES || bytes%sizeof(WCHAR))return ERROR_INVALID_DATA;
    memcpy(header,payload,sizeof(*header));
    if(header->console_mask>7)return ERROR_INVALID_DATA;
    cursor=(WCHAR *)(payload+sizeof(*header));
    remaining=(bytes-sizeof(*header))/sizeof(WCHAR);
    for(i=0;i<3;++i) {
        DWORD count=header->characters[i];
        if(count<(i ? 2u : 1u) || count>32767 || count>remaining ||
            wcsnlen_s(cursor,count)!=count-1)return ERROR_INVALID_DATA;
        strings[i]=cursor;
        cursor+=count;
        remaining-=count;
    }
    if(!remaining || header->characters[3]!=remaining ||
        environment_chars(cursor,remaining)!=remaining)return ERROR_INVALID_DATA;
    strings[3]=cursor;
    return ERROR_SUCCESS;
}
