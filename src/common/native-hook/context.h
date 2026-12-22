#pragma once
#include <windows.h>
#include "common/protocol/native_hook.h"
typedef struct nthook_context {
    DWORD run16_id,mode;
    DWORD creation_flags; /* One redirected launch, never descendant policy. */
    HANDLE frontend,execution;
    WCHAR launcher[MAX_PATH],hook[MAX_PATH],hook64[MAX_PATH];
} nthook_context;
EXTERN_C DWORD nthook_context_parse(nthook_context *context,const void *packet,DWORD bytes,DWORD machine);
EXTERN_C DWORD nthook_context_read(nthook_context *context,BOOL *found);
EXTERN_C DWORD nthook_context_paths(nthook_context *context);
