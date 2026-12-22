#include "common/codec/native_launch.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* MIDL measures WCHARs. The 1 MiB limit includes the original 64-byte envelope. */
#define FIELD_BUDGET ((NATIVE_LAUNCH_MAX_BYTES-64u)/sizeof(WCHAR))
static DWORD field_length(unsigned index,PCWSTR text,DWORD available)
{
    if(!text || !available)return 0;
    if(index<3) {
        DWORD limit=available<32767 ? available : 32767;
        size_t n=wcsnlen_s(text,limit);
        return n==limit || (index && !n) ? 0 : (DWORD)n+1;
    }
    if(!*text)return available>=2 && !text[1] ? 2 : 0;
    for(DWORD i=1;i<available;++i)
        if(!text[i-1] && !text[i])return i+1;
    return 0;
}

DWORD native_launch_view(VDM_NATIVE *v,const run16_native_start *start)
{
    if(!start || !start->command || !*start->command || !start->directory ||
       !*start->directory || !start->environment || start->console_mask>7)return ERROR_INVALID_PARAMETER;
    PCWSTR fields[]={start->application ? start->application : L"",start->command,
                     start->directory,*start->environment ? start->environment : L"\0"};
    DWORD left=FIELD_BUDGET;
    v->console_mask=start->console_mask;
    for(unsigned i=0;i<3;++i)v->standard[i]=(ULONG_PTR)start->standard[i];
    for(unsigned i=0;i<ARRAYSIZE(fields);++i) {
        DWORD n=field_length(i,fields[i],left);
        if(!n)return i==3 ? ERROR_BUFFER_OVERFLOW : ERROR_FILENAME_EXCED_RANGE;
        v->fields[i].data=(WCHAR *)fields[i];
        v->fields[i].size=n;
        left-=n;
    }
    return ERROR_SUCCESS;
}

DWORD native_launch_validate(const VDM_NATIVE *v)
{
    if(!v || v->console_mask>7)return ERROR_INVALID_DATA;
    DWORD left=FIELD_BUDGET;
    for(unsigned i=0;i<ARRAYSIZE(v->fields);++i) {
        const VDM_TEXT *f=v->fields+i;
        if(!f->size || f->size>left || field_length(i,f->data,f->size)!=f->size)return ERROR_INVALID_DATA;
        left-=f->size;
    }
    return ERROR_SUCCESS;
}

void native_launch_free(VDM_NATIVE *v)
{
    for(unsigned i=0;i<ARRAYSIZE(v->fields);++i)free(v->fields[i].data);
    ZeroMemory(v,sizeof(*v));
}

DWORD native_launch_copy(VDM_NATIVE *dst,const VDM_NATIVE *src)
{
    ZeroMemory(dst,sizeof(*dst));
    dst->console_mask=src->console_mask;
    memcpy(dst->standard,src->standard,sizeof(dst->standard));
    for(unsigned i=0;i<ARRAYSIZE(dst->fields);++i) {
        size_t bytes=src->fields[i].size*sizeof(WCHAR);
        dst->fields[i].data=malloc(bytes);
        if(!dst->fields[i].data) {
            native_launch_free(dst);
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        dst->fields[i].size=src->fields[i].size;
        memcpy(dst->fields[i].data,src->fields[i].data,bytes);
    }
    return ERROR_SUCCESS;
}
