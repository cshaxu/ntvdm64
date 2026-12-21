#include <stdlib.h>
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

/* Keep the previous 1 MiB admission limit including its 64-byte envelope. */
#define MAX_CHARS ((NATIVE_LAUNCH_MAX_BYTES-64u)/sizeof(WCHAR))

DWORD native_launch_view(VDM_NATIVE *v,const run16_native_start *start)
{
    DWORD i,left=MAX_CHARS;
    if(!start || !start->command || !*start->command || !start->directory ||
        !*start->directory || !start->environment || start->console_mask>7)return ERROR_INVALID_PARAMETER;
    v->console_mask=start->console_mask;
    v->fields[0].data=(WCHAR *)(start->application ? start->application : L"");
    v->fields[1].data=(WCHAR *)start->command;
    v->fields[2].data=(WCHAR *)start->directory;
    for(i=0;i<3;++i) {
        DWORD n=(DWORD)wcsnlen_s(v->fields[i].data,32767)+1;
        if(n>32767)return ERROR_FILENAME_EXCED_RANGE;
        v->fields[i].size=n;left-=n;
        v->standard[i]=(ULONG_PTR)start->standard[i];
    }
    v->fields[3].data=(WCHAR *)(*start->environment ? start->environment : L"\0");
    v->fields[3].size=environment_chars(v->fields[3].data,left);
    return v->fields[3].size ? ERROR_SUCCESS : ERROR_BUFFER_OVERFLOW;
}

DWORD native_launch_validate(const VDM_NATIVE *v)
{
    DWORD i,left=MAX_CHARS;
    if(!v || v->console_mask>7)return ERROR_INVALID_DATA;
    for(i=0;i<4;++i) {
        const VDM_TEXT *f=v->fields+i;
        if(!f->data || !f->size || f->size>left)return ERROR_INVALID_DATA;
        if(i==3 ? environment_chars(f->data,f->size)!=f->size :
            (f->size>32767 || (i && f->size<2) || wcsnlen_s(f->data,f->size)!=f->size-1))return ERROR_INVALID_DATA;
        left-=f->size;
    }
    return ERROR_SUCCESS;
}

void native_launch_free(VDM_NATIVE *v)
{
    unsigned i;
    for(i=0;i<4;++i)free(v->fields[i].data);
    ZeroMemory(v,sizeof(*v));
}

DWORD native_launch_copy(VDM_NATIVE *dst,const VDM_NATIVE *src)
{
    unsigned i;
    ZeroMemory(dst,sizeof(*dst));
    dst->console_mask=src->console_mask;
    CopyMemory(dst->standard,src->standard,sizeof(dst->standard));
    for(i=0;i<4;++i) {
        size_t bytes=src->fields[i].size*sizeof(WCHAR);
        dst->fields[i].data=malloc(bytes);
        if(!dst->fields[i].data){native_launch_free(dst);return ERROR_NOT_ENOUGH_MEMORY;}
        dst->fields[i].size=src->fields[i].size;
        memcpy(dst->fields[i].data,src->fields[i].data,bytes);
    }
    return ERROR_SUCCESS;
}
