#pragma once
#include "common/protocol/native_hook.h"
#define NTHOOK_MACHINE (sizeof(void *) == 8 ? IMAGE_FILE_MACHINE_AMD64 : IMAGE_FILE_MACHINE_I386)
typedef struct nthook_context {
    DWORD run16_id, mode, creation_flags;
    HANDLE frontend, execution;
    WCHAR launcher[MAX_PATH], hook[MAX_PATH], hook64[MAX_PATH];
} nthook_context;
EXTERN_C DWORD nthook_context_paths(nthook_context *);
EXTERN_C DWORD nthook_context_read(nthook_context *, BOOL *found);
EXTERN_C DWORD nthook_context_parse(nthook_context *, const void *, DWORD bytes, DWORD machine);
