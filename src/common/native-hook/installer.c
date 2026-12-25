#include <wchar.h>
#include "common/native-hook/installer_interface.h"
#include "lib-win32/process-image/resource_id_interface.h"
#include "lib-win32/process-image/native_image_interface.h"
#include "lib-win32/file/identity_interface.h"
#include "lib-win32/handle/duplicate_interface.h"
#include "lib-win32/process-hook/helper_interface.h"
#include "lib-win32/process-hook/payload_interface.h"
#include "lib-win32/process-hook/staging_interface.h"
#include "lib-win32/process-image/image_interface.h"

DWORD common_native_hook_launcher_target(HANDLE child, const common_native_hook_context *ctx, BOOL *launcher)
{
    if (!child || !ctx || !launcher) return ERROR_INVALID_PARAMETER;
    WCHAR image[MAX_PATH+32];
    DWORD error = lib_win32_process_image_native_process_path(child, image, ARRAYSIZE(image));
    return error ? error : lib_win32_file_same(image, ctx->launcher, launcher);
}
static PCWSTR common_native_hook_hook_path(const common_native_hook_context *ctx, WORD machine)
{
    return machine == IMAGE_FILE_MACHINE_AMD64 ? ctx->hook64 : ctx->hook;
}
DWORD common_native_hook_helper_apply(HANDLE child, const void *data, DWORD bytes, PCWSTR dll, void *unused)
{
    common_native_hook_context ctx;
    char name[2*MAX_PATH];
    BOOL lossy = FALSE;
    (void)unused;
    WORD machine;
    DWORD error = lib_win32_process_image_machine(child, &machine);
    if (error) return error;
    if (machine != COMMON_NATIVE_HOOK_MACHINE) return ERROR_BAD_EXE_FORMAT;
    error = common_native_hook_context_parse(&ctx, data, bytes, COMMON_NATIVE_HOOK_MACHINE);
    if (error || ctx.mode != COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT) return ERROR_INVALID_DATA;
    if (!dll || _wcsicmp(dll, common_native_hook_hook_path(&ctx, machine))) return ERROR_INVALID_NAME;
    if (!WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, dll, -1, name, sizeof(name), NULL, &lossy))
        return GetLastError();
    if (lossy) return ERROR_NO_UNICODE_TRANSLATION;
    return lib_win32_process_hook_stage_process(child, name, data, bytes);
}
DWORD common_native_hook_install(HANDLE child, const common_native_hook_context *ctx, DWORD mode)
{
    WORD machine;
    if (!child || !ctx || (ctx->creation_flags & ~COMMON_PROTOCOL_NATIVE_HOOK_CREATION_FLAGS) ||
        !!ctx->frontend != !!ctx->execution) return ERROR_INVALID_PARAMETER;
    BOOL launcher;
    DWORD error = lib_win32_process_image_machine(child, &machine);
    if (error) return error;
    error = common_native_hook_launcher_target(child, ctx, &launcher);
    if (error) return error;
    if ((!launcher && ctx->creation_flags) || (mode != COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT && !(launcher && mode == COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER)))
        return ERROR_INVALID_PARAMETER;
    PCWSTR path = launcher ? ctx->launcher : common_native_hook_hook_path(ctx, machine);
    error = lib_win32_process_image_match_version(path);
    if (error) return error;
    common_protocol_native_hook_packet p = {0};
    p.version = COMMON_PROTOCOL_NATIVE_HOOK_VERSION;
    p.mode = launcher ? COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER : mode;
    p.machine = machine;
    p.run16_id = ctx->run16_id;
    p.flags = ctx->creation_flags;
    PCWSTR names[] = {ctx->launcher, ctx->hook, ctx->hook64};
    PWSTR next = p.paths;
    for (int i = 0; i < 3; ++i) {
        size_t n = wcsnlen(names[i], MAX_PATH);
        if (!n || n == MAX_PATH) return ERROR_BAD_PATHNAME;
        wmemcpy(next, names[i], n+1);
        next += n+1;
    }
    p.bytes = (DWORD)((BYTE *)next - (BYTE *)&p);
    HANDLE a = NULL, b = NULL, self = GetCurrentProcess();
    if (ctx->frontend) {
        error = lib_win32_handle_duplicate(self, ctx->frontend, child, &a);
        if (!error) error = lib_win32_handle_duplicate(self, ctx->execution, child, &b);
        p.frontend = (ULONG_PTR)a;
        p.execution = (ULONG_PTR)b;
    }
    if (!error) {
        if (launcher) error = lib_win32_process_hook_payload_write(child, &p, p.bytes);
        else if (machine == COMMON_NATIVE_HOOK_MACHINE) error = common_native_hook_helper_apply(child, &p, p.bytes, path, NULL);
        else error = lib_win32_process_hook_install_helper(child, path, &p, p.bytes, CreateProcessW);
    }
    if (error) {
        if (a) lib_win32_handle_close_remote(child, a);
        if (b) lib_win32_handle_close_remote(child, b);
    }
    return error;
}
