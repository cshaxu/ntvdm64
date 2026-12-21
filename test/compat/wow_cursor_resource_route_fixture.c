#include <windows.h>
#include <stdio.h>
#include "wow-picture.inc"
#define wow_private_user_load_create_cursor_icon(h,m,v,n,s,d,k,f) \
    picture((HINSTANCE)(h),(LPSTR)(m),v,(PCSTR)(n),s,d,(LPSTR)(k),f)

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
} ResourceCall;

static ResourceCall captured;
static HCURSOR provider_result;

HCURSOR WINAPI fixture_create_cursor_from_resource(PBYTE bits, DWORD size,
    BOOL icon, DWORD version, int width, int height, UINT flags)
{
    captured = (ResourceCall){captured.calls + 1, TRUE, NULL, bits,
        size, icon, version, width, height, flags};
    return provider_result;
}

HANDLE WINAPI fixture_load_cursor_image(HINSTANCE module, LPCWSTR name,
    UINT type, int width, int height, UINT flags)
{
    if (type != IMAGE_ICON && type != IMAGE_CURSOR) ExitProcess(2);
    captured = (ResourceCall){captured.calls + 1, FALSE, module, name,
        0, type == IMAGE_ICON, 0, width, height, flags};
    return provider_result;
}

#define CHECK(condition) do { if (!(condition)) { \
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
        provider_result = (HCURSOR)(ULONG_PTR)(i + 2);
        CHECK(wow_private_user_load_create_cursor_icon(module, NULL, 0x301,
            name, sizeof(bits), bits, type, FALSE) == provider_result);
        CHECK(captured.calls == 2 * i + 1 && captured.memory &&
            captured.source == bits && captured.size == sizeof(bits) &&
            captured.icon == icon && captured.version == 0x30000 &&
            captured.width == 0 && captured.height == 0 && captured.flags == flags);

        CHECK(wow_private_user_load_create_cursor_icon(module, NULL, 0x100,
            name, 0, NULL, type, TRUE) == provider_result);
        CHECK(captured.calls == 2 * i + 2 && !captured.memory &&
            captured.module == module && captured.source == name &&
            captured.icon == icon && captured.width == 0 && captured.height == 0 &&
            captured.flags == flags);
    }

    CHECK(!wow_private_user_load_create_cursor_icon(module, NULL, 0x301,
        name, 0, bits, RT_CURSOR, FALSE));
    CHECK(!wow_private_user_load_create_cursor_icon(module, NULL, 0x301,
        name, 0, NULL, RT_MENU, FALSE));
    CHECK(captured.calls == 4);
    provider_result = NULL;
    CHECK(!wow_private_user_load_create_cursor_icon(module, NULL, 0x301,
        name, sizeof(bits), bits, RT_CURSOR, FALSE));
    CHECK(captured.calls == 5 && captured.memory);
    CHECK(!wow_private_user_load_create_cursor_icon(module, NULL, 0x301,
        name, 0, NULL, RT_ICON, FALSE));
    CHECK(captured.calls == 6 && !captured.memory);
    puts("WOW_CURSOR_RESOURCE_ROUTE_PASS memory=2 named=2 rejected=2 provider_failure=2");
    return 0;
}
