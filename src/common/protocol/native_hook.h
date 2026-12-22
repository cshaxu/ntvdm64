#pragma once
#include <windows.h>
#include <stddef.h>
#include <stdint.h>
#define NATIVE_HOOK_VERSION 7u
#define NATIVE_HOOK_SEPARATE_WOW 0x00000800u
#define NATIVE_HOOK_FORCE_DOS 0x00002000u
#define NATIVE_HOOK_CREATION_FLAGS (NATIVE_HOOK_SEPARATE_WOW | NATIVE_HOOK_FORCE_DOS)
#define NATIVE_HOOK_INTERCEPT 1u
#define NATIVE_HOOK_LAUNCHER 2u
typedef struct native_hook_packet {
    uint32_t bytes,version,run16_id,mode,machine,flags,reserved;
    uint64_t frontend,execution;
    WCHAR paths[3*MAX_PATH]; /* Three adjacent terminated strings, only occupied bytes sent. */
} native_hook_packet;
#define NATIVE_HOOK_HEADER offsetof(native_hook_packet,paths)
C_ASSERT(NATIVE_HOOK_HEADER==48);
