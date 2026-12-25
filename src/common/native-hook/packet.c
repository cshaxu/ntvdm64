#include "common/native-hook/context_interface.h"
#include <wchar.h>
DWORD common_native_hook_context_parse(common_native_hook_context *out, const void *data, DWORD bytes, DWORD machine)
{
    if (!out || !data) return ERROR_INVALID_PARAMETER;
    ZeroMemory(out,sizeof(*out));
    common_protocol_native_hook_packet aligned;
    if (bytes > sizeof(aligned)) return ERROR_INVALID_DATA;
    memcpy(&aligned,data,bytes);
    const common_protocol_native_hook_packet *p = &aligned;
    if (bytes <= COMMON_PROTOCOL_NATIVE_HOOK_HEADER ||
        bytes % sizeof(WCHAR) || bytes != p->bytes || p->version != COMMON_PROTOCOL_NATIVE_HOOK_VERSION ||
        p->machine != machine || p->reserved || !!p->frontend != !!p->execution ||
        p->frontend >= UINTPTR_MAX || p->execution >= UINTPTR_MAX ||
        (p->mode != COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER && p->mode != COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT) ||
        (p->flags & ~(p->mode == COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER ? COMMON_PROTOCOL_NATIVE_HOOK_CREATION_FLAGS : 0u)))
        return ERROR_INVALID_DATA;
    PCWSTR cursor = p->paths, end = cursor + (bytes - COMMON_PROTOCOL_NATIVE_HOOK_HEADER) / sizeof(WCHAR);
    PWSTR fields[] = {out->launcher, out->hook, out->hook64};
    for (int i = 0; i < 3; ++i) {
        PCWSTR stop = wmemchr(cursor, 0, end - cursor);
        if (!stop || stop - cursor < 3 || stop - cursor >= MAX_PATH ||
            cursor[1] != L':' || (cursor[2] != L'/' && cursor[2] != L'\\')) return ERROR_INVALID_DATA;
        wmemcpy(fields[i], cursor, stop - cursor + 1);
        cursor = stop + 1;
    }
    if (cursor != end) return ERROR_INVALID_DATA;
    out->run16_id = p->run16_id;
    out->creation_flags = p->flags;
    out->mode = p->mode;
    out->frontend = (HANDLE)(ULONG_PTR)p->frontend;
    out->execution = (HANDLE)(ULONG_PTR)p->execution;
    return 0;
}
