#pragma once
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#define COMMON_PROTOCOL_NATIVE_HOOK_VERSION 7u
#define COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT 1u
#define COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER 2u
#define COMMON_PROTOCOL_NATIVE_HOOK_SEPARATE_WOW 0x800u
#define COMMON_PROTOCOL_NATIVE_HOOK_FORCE_DOS 0x2000u
#define COMMON_PROTOCOL_NATIVE_HOOK_CREATION_FLAGS (COMMON_PROTOCOL_NATIVE_HOOK_SEPARATE_WOW | COMMON_PROTOCOL_NATIVE_HOOK_FORCE_DOS)
typedef struct common_protocol_native_hook_packet {
    uint32_t bytes, version, run16_id, mode, machine, flags, reserved;
    uint64_t frontend, execution;
    WCHAR paths[MAX_PATH * 3];
} common_protocol_native_hook_packet;
#define COMMON_PROTOCOL_NATIVE_HOOK_HEADER offsetof(common_protocol_native_hook_packet, paths)
C_ASSERT(COMMON_PROTOCOL_NATIVE_HOOK_HEADER == 48);
