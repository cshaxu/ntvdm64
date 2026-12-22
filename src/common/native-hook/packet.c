#include "common/native-hook/context.h"
#include <wchar.h>
DWORD nthook_context_parse(nthook_context *context,const void *packet,DWORD bytes,DWORD machine)
{
    native_hook_packet header;
    if(!context || !packet)return ERROR_INVALID_PARAMETER;
    ZeroMemory(context,sizeof(*context));
    if(bytes<NATIVE_HOOK_HEADER || bytes>sizeof(header) || bytes%sizeof(WCHAR))return ERROR_INVALID_DATA;
    memcpy(&header,packet,bytes);
    if(header.bytes!=bytes || header.version!=NATIVE_HOOK_VERSION ||
       (header.mode!=NATIVE_HOOK_INTERCEPT && header.mode!=NATIVE_HOOK_LAUNCHER) ||
       header.machine!=machine ||
       (header.flags & ~NATIVE_HOOK_CREATION_FLAGS) ||
       (header.flags && header.mode!=NATIVE_HOOK_LAUNCHER) ||
       header.reserved ||
       !!header.frontend!=!!header.execution ||
       header.frontend>(uint64_t)(ULONG_PTR)-1 || header.execution>(uint64_t)(ULONG_PTR)-1)return ERROR_INVALID_DATA;
    PWSTR paths[]={context->launcher,context->hook,context->hook64};
    PCWSTR next=header.paths,end=next+(bytes-NATIVE_HOOK_HEADER)/sizeof(WCHAR);
    for(unsigned i=0;i<ARRAYSIZE(paths);++i) {
        size_t chars=wcsnlen_s(next,end-next);
        if(chars<3 || chars>=MAX_PATH || next+chars==end ||
           next[1]!=L':' || (next[2]!=L'\\' && next[2]!=L'/'))return ERROR_INVALID_DATA;
        memcpy(paths[i],next,(chars+1)*sizeof(WCHAR));
        next+=chars+1;
    }
    if(next!=end)return ERROR_INVALID_DATA;
    context->run16_id=header.run16_id;
    context->mode=header.mode;
    context->creation_flags=header.flags;
    context->frontend=(HANDLE)(ULONG_PTR)header.frontend;
    context->execution=(HANDLE)(ULONG_PTR)header.execution;
    return ERROR_SUCCESS;
}
