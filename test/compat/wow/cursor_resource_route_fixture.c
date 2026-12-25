#include <windows.h>
#include <stdio.h>
#include "wow-picture.inc"
#define wow_private_user_load_create_cursor_icon(h,m,v,n,s,d,k,f) \
    compat_wow_picture((HINSTANCE)(h),(LPSTR)(m),v,(PCSTR)(n),s,d,(LPSTR)(k),f)

typedef struct {
    unsigned calls;
    BOOL memory;
    HANDLE module;
    const void *source;
    DWORD size;
    BOOL icon;
    DWORD version;
    int width;
    int height;
    UINT flags;
} compat_wow_test_resource_call;

static compat_wow_test_resource_call compat_wow_test_captured;
static HCURSOR compat_wow_test_provider_result;

HCURSOR WINAPI compat_wow_test_fixture_create_cursor_from_resource(PBYTE bits, DWORD size,
    BOOL icon, DWORD version, int width, int height, UINT flags)
{
    compat_wow_test_captured = (compat_wow_test_resource_call){compat_wow_test_captured.calls + 1, TRUE, NULL, bits,
        size, icon, version, width, height, flags};
    return compat_wow_test_provider_result;
}

HANDLE WINAPI compat_wow_test_fixture_load_cursor_image(HINSTANCE module, LPCWSTR name,
    UINT type, int width, int height, UINT flags)
{
    if (type != IMAGE_ICON && type != IMAGE_CURSOR) ExitProcess(2);
    compat_wow_test_captured = (compat_wow_test_resource_call){compat_wow_test_captured.calls + 1, FALSE, module, name,
        0, type == IMAGE_ICON, 0, width, height, flags};
    return compat_wow_test_provider_result;
}

#define COMPAT_WOW_TEST_CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "WOW cursor resource route failed at line %d\n", __LINE__); \
    return 1; } } while (0)

int main(void)
{
    static const UINT shared_default = LR_SHARED | LR_DEFAULTSIZE;
    BYTE bits[4] = {0};
    HINSTANCE module = (HINSTANCE)(ULONG_PTR)1;
    LPCWSTR name = MAKEINTRESOURCEW(17);
    unsigned i;

    for (i = 0; i < 2; ++i) {
        BOOL icon = i != 0;
        LPTSTR type = icon ? RT_ICON : RT_CURSOR;
        UINT flags = shared_default | (icon ? 0 : LR_MONOCHROME);
        compat_wow_test_provider_result = (HCURSOR)(ULONG_PTR)(i + 2);
        COMPAT_WOW_TEST_CHECK(wow_private_user_load_create_cursor_icon(module, NULL, 0x301,
            name, sizeof(bits), bits, type, FALSE) == compat_wow_test_provider_result);
        COMPAT_WOW_TEST_CHECK(compat_wow_test_captured.calls == 2 * i + 1 && compat_wow_test_captured.memory &&
            compat_wow_test_captured.source == bits && compat_wow_test_captured.size == sizeof(bits) &&
            compat_wow_test_captured.icon == icon && compat_wow_test_captured.version == 0x30000 &&
            compat_wow_test_captured.width == 0 && compat_wow_test_captured.height == 0 && compat_wow_test_captured.flags == flags);

        COMPAT_WOW_TEST_CHECK(wow_private_user_load_create_cursor_icon(module, NULL, 0x100,
            name, 0, NULL, type, TRUE) == compat_wow_test_provider_result);
        COMPAT_WOW_TEST_CHECK(compat_wow_test_captured.calls == 2 * i + 2 && !compat_wow_test_captured.memory &&
            compat_wow_test_captured.module == module && compat_wow_test_captured.source == name &&
            compat_wow_test_captured.icon == icon && compat_wow_test_captured.width == 0 && compat_wow_test_captured.height == 0 &&
            compat_wow_test_captured.flags == flags);
    }

    COMPAT_WOW_TEST_CHECK(!wow_private_user_load_create_cursor_icon(module, NULL, 0x301,
        name, 0, bits, RT_CURSOR, FALSE));
    COMPAT_WOW_TEST_CHECK(!wow_private_user_load_create_cursor_icon(module, NULL, 0x301,
        name, 0, NULL, RT_MENU, FALSE));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_captured.calls == 4);
    compat_wow_test_provider_result = NULL;
    COMPAT_WOW_TEST_CHECK(!wow_private_user_load_create_cursor_icon(module, NULL, 0x301,
        name, sizeof(bits), bits, RT_CURSOR, FALSE));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_captured.calls == 5 && compat_wow_test_captured.memory);
    COMPAT_WOW_TEST_CHECK(!wow_private_user_load_create_cursor_icon(module, NULL, 0x301,
        name, 0, NULL, RT_ICON, FALSE));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_captured.calls == 6 && !compat_wow_test_captured.memory);
    puts("WOW_CURSOR_RESOURCE_ROUTE_PASS memory=2 named=2 rejected=2 provider_failure=2");
    return 0;
}
