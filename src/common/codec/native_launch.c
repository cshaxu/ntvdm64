#include "common/codec/native_launch_interface.h"
#include <stdlib.h>
#include <string.h>
#define COMMON_CODEC_TEXT_LIMIT ((COMMON_CODEC_NATIVE_LAUNCH_MAX_BYTES - 64u) / sizeof(WCHAR))

/* Find the first complete terminator, including both environment NULs. */
static DWORD common_codec_extent(PCWSTR s, DWORD limit, BOOL block)
{
    for (DWORD i = 0; i < limit; ++i)
        if (!s[i] && (!block || (i && !s[i-1]))) return i + 1;
    return 0;
}
DWORD common_codec_native_launch_validate(const VDM_NATIVE *v)
{
    DWORD left = COMMON_CODEC_TEXT_LIMIT;
    if (!v || v->console_mask > 7) return ERROR_INVALID_DATA;
    for (int i = 0; i < 4; ++i) {
        VDM_TEXT f = v->fields[i];
        if (!f.data || !f.size || f.size > left || (i != 3 && f.size > 32767) ||
            (i && !*f.data && !(i == 3 && f.size == 2)) ||
            common_codec_extent(f.data, f.size, i == 3) != f.size) return ERROR_INVALID_DATA;
        left -= f.size;
    }
    return 0;
}
DWORD common_codec_native_launch_view(VDM_NATIVE *v, const common_codec_run16_native_start *s)
{
    if (!v || !s || !s->environment) return ERROR_INVALID_PARAMETER;
    PCWSTR strings[] = {s->application ? s->application : L"", s->command,
        s->directory, *s->environment ? s->environment : L"\0"};
    v->console_mask = s->console_mask;
    for (int i = 0; i < 3; ++i) v->standard[i] = (INT64)(ULONG_PTR)s->standard[i];
    for (int i = 0; i < 4; ++i) {
        if (!strings[i]) return ERROR_INVALID_PARAMETER;
        v->fields[i].data = (PWSTR)strings[i];
        v->fields[i].size = common_codec_extent(strings[i], i == 3 ? COMMON_CODEC_TEXT_LIMIT : 32767, i == 3);
    }
    return common_codec_native_launch_validate(v) ? ERROR_INVALID_PARAMETER : 0;
}
void common_codec_native_launch_free(VDM_NATIVE *v)
{
    if (!v) return;
    for (int i = 0; i < 4; ++i) free(v->fields[i].data);
    ZeroMemory(v, sizeof(*v));
}
DWORD common_codec_native_launch_copy(VDM_NATIVE *out, const VDM_NATIVE *v)
{
    if (!out || out == v) return ERROR_INVALID_PARAMETER;
    ZeroMemory(out, sizeof(*out));
    out->console_mask = v->console_mask;
    memcpy(out->standard, v->standard, sizeof(v->standard));
    for (int i = 0; i < 4; ++i) {
        size_t bytes = v->fields[i].size * sizeof(WCHAR);
        out->fields[i].data = malloc(bytes);
        if (!out->fields[i].data) {
            common_codec_native_launch_free(out);
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        out->fields[i].size = v->fields[i].size;
        memcpy(out->fields[i].data, v->fields[i].data, bytes);
    }
    return 0;
}
