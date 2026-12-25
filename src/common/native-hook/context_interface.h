#pragma once
#include "common/protocol/native_hook_interface.h"
#define COMMON_NATIVE_HOOK_MACHINE (sizeof(void *) == 8 ? IMAGE_FILE_MACHINE_AMD64 : IMAGE_FILE_MACHINE_I386)
typedef struct common_native_hook_context {
    DWORD run16_id, mode, creation_flags;
    HANDLE frontend, execution;
    WCHAR launcher[MAX_PATH], hook[MAX_PATH], hook64[MAX_PATH];
} common_native_hook_context;
EXTERN_C DWORD common_native_hook_context_paths(common_native_hook_context *);
EXTERN_C DWORD common_native_hook_context_read(common_native_hook_context *, BOOL *found);
EXTERN_C DWORD common_native_hook_context_parse(common_native_hook_context *, const void *, DWORD bytes, DWORD machine);
