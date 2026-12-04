#include "wow_button_resource_provider.h"
#include "non-mvdm/windows/core/w32inc/w32gdip.h"
#include "wow_control_draw_state.h"
#include "wow_edit_entry_bindings.h"
#include "wow_edit_native_bindings.h"
#include <stdio.h>

/* Original drawing body with real GDI; explicit context and PolyPatBlt leaf.
 * No claim of native control entry or real guest acceptance. */
__declspec(thread) wow_edit_context *wow_edit_current;
/* Explicit fixture task input; the product obtains this from its bound task. */
#include "wow_task_init_bindings.h"
const wow_task_client_info *WINAPI wow_edit_client_info(void)
{
    static const wow_task_client_info info = { WOW_TASK_TIF_16BIT, 0x030a, 0, 0 };
    return &info;
}
DWORD WINAPI wow_edit_native_GdiGetCodePage(HDC dc)
{
    typedef DWORD (WINAPI *provider)(HDC);
    provider call = (provider)GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "GdiGetCodePage");
    return call ? call(dc) : 0;
}
BOOL WINAPI wow_edit_native_GdiValidateHandle(HANDLE object)
{
    typedef BOOL (WINAPI *provider)(HANDLE);
    provider call = (provider)GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "GdiValidateHandle");
    return call ? call(object) : FALSE;
}
DWORD WINAPI wow_edit_native_SetLayoutWidth(HDC dc, LONG width, DWORD layout)
{
    typedef DWORD (WINAPI *layout_fn)(HDC, LONG, DWORD);
    layout_fn call = (layout_fn)GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "SetLayoutWidth");
    return call ? call(dc, width, layout) : GDI_ERROR;
}
static unsigned failures, unions;
static __declspec(thread) unsigned dc_failure, dc_calls, bitmap_calls;
HBITMAP WINAPI draw_state_create_bitmap(int w, int h, UINT planes, UINT bits, const void *data)
{ ++bitmap_calls; return CreateBitmap(w, h, planes, bits, data); }
static __declspec(thread) unsigned select_failure, select_calls;
static __declspec(thread) HGDIOBJ failed_bitmap;
HGDIOBJ WINAPI draw_state_select_object(HDC dc, HGDIOBJ object)
{
    if (select_failure && !select_calls && wow_control_draw_current &&
            dc == wow_control_draw_current->gray_dc && GetObjectType(object) == OBJ_BITMAP) {
        ++select_calls;
        failed_bitmap = object;
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return select_failure == 1 ? NULL : HGDI_ERROR;
    }
    return SelectObject(dc, object);
}
HDC WINAPI draw_state_create_dc(HDC dc)
{
    ++dc_calls;
    if (dc_failure && dc_calls == dc_failure) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    return CreateCompatibleDC(dc);
}
static BOOL nested, raise_callback, select_borrowed, check_origin;
static HBITMAP borrowed;
#define DRAW_EXCEPTION 0xe0477116u
#define CHECK(x) do { if (!(x)) { ++failures; printf("FAIL line=%d\n", __LINE__); } } while (0)

BOOL WINAPI wow_edit_native_PolyPatBlt(HDC dc, DWORD operation,
    PPOLYPATBLT rectangles, DWORD count, DWORD mode)
{
    typedef BOOL (WINAPI *native_fn)(HDC, DWORD, PPOLYPATBLT, DWORD, DWORD);
    native_fn function = (native_fn)GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "PolyPatBlt");
    CHECK(function != NULL && count == 1 && rectangles != NULL);
    if (!function || !rectangles || count != 1) return FALSE;
    CHECK(rectangles[0].cx == 7 && rectangles[0].cy == 3);
    ++unions;
    return function(dc, operation, rectangles, count, mode);
}
/* Direct aliases select the restored local bodies, not USER32 import thunks. */
#pragma comment(linker, "/alternatename:_original_tab_extent@20=_GetTabbedTextExtentW@20")
#pragma comment(linker, "/alternatename:_original_tab_out@32=_TabbedTextOutW@32")
#pragma comment(linker, "/alternatename:_original_draw_text@20=_DrawTextW@20")
DWORD WINAPI original_tab_extent(HDC, LPCWSTR, int, int, const INT *);
LONG WINAPI original_tab_out(HDC, int, int, LPCWSTR, int, int, const INT *, int);
int WINAPI original_draw_text(HDC, LPCWSTR, int, LPRECT, UINT);
#pragma comment(linker, "/alternatename:_original_draw_state_w@40=_DrawStateW@40")
#pragma comment(linker, "/alternatename:_original_draw_state_a@40=_DrawStateA@40")
BOOL WINAPI original_draw_state_w(HDC,HBRUSH,DRAWSTATEPROC,LPARAM,WPARAM,int,int,int,int,UINT);
BOOL WINAPI original_draw_state_a(HDC,HBRUSH,DRAWSTATEPROC,LPARAM,WPARAM,int,int,int,int,UINT);
int WINAPI wow_edit_native_GdiGetCharDimensions(HDC dc, TEXTMETRICW *metrics, LPINT height)
{
    typedef int (WINAPI *dimensions_proc)(HDC, TEXTMETRICW *, LPINT);
    dimensions_proc function = (dimensions_proc)GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "GdiGetCharDimensions");
    CHECK(function != NULL);
    return function ? function(dc, metrics, height) : 0;
}
DWORD WINAPI wow_original_GetTabbedTextExtentA(HDC, LPCSTR, int, int, const INT *);
static void check_tab_text(HDC dc, wow_edit_context *context)
{
    typedef DWORD (WINAPI *extent_proc)(HDC, LPCWSTR, int, int, const INT *);
    typedef int (WINAPI *draw_proc)(HDC, LPCWSTR, int, LPRECT, UINT);
    extent_proc native_extent = (extent_proc)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetTabbedTextExtentW");
    draw_proc native_draw = (draw_proc)GetProcAddress(GetModuleHandleW(L"user32.dll"), "DrawTextW");
    const WCHAR text[] = L"a\tb";
    INT tabs[] = {32, 80}, height;
    RECT local = {0,0,80,40}, system = local;
    DWORD extent;
    CHECK(native_extent && native_draw);
    if (!native_extent || !native_draw) return;
    context->cxSysFontChar = wow_edit_native_GdiGetCharDimensions(dc, &context->tmSysFont, &height);
    context->cySysFontChar = height;
    extent = native_extent(dc, text, 3, 2, tabs);
    CHECK(original_tab_extent(dc, text, 3, 2, tabs) == extent);
    CHECK((DWORD)original_tab_out(dc, 0, 0, text, 3, 2, tabs, 0) == extent);
    /* XP accepts an empty run and preserves its measured line height. */
    CHECK(original_tab_extent(dc, text, 0, 0, NULL) == MAKELONG(0, height));
    CHECK(original_tab_extent(dc, text, -1, 2, tabs) == extent);
    CHECK(wow_original_GetTabbedTextExtentA(dc, "a\tb", -1, 2, tabs) == extent);
    CHECK(wow_original_GetTabbedTextExtentA(dc, "a\tb", 3, 2, tabs) == extent);
    CHECK(original_draw_text(dc, text, -2, &local, DT_CALCRECT) == 0);
    CHECK(original_draw_text(dc, text, 3, &local, DT_CALCRECT | DT_EXPANDTABS) ==
          native_draw(dc, text, 3, &system, DT_CALCRECT | DT_EXPANDTABS));
    CHECK(EqualRect(&local, &system));
}
static BOOL CALLBACK paint(HDC dc, LPARAM data, WPARAM parameter, int width, int height)
{
    wow_control_draw_context *outer = wow_control_draw_current;
    (void)parameter;
    CHECK(outer != NULL);
    if (check_origin) {
        POINT origin;
        CHECK(GetViewportOrgEx(dc, &origin) && origin.x == 14 && origin.y == 16);
    }
    if (data) CHECK(outer != (wow_control_draw_context *)data);
    if (nested) {
        nested = FALSE;
        CHECK(!wow_control_draw_state(dc, NULL, paint, (LPARAM)outer, 0, 0, 0, 2, 2, DST_COMPLEX));
        CHECK(wow_control_draw_current == outer);
        CHECK(original_draw_state_w(dc, NULL, NULL, (LPARAM)L"x", 1, 0, 0, 7, 3, DST_TEXT));
        CHECK(original_draw_state_a(dc, NULL, NULL, (LPARAM)"x", 1, 0, 0, 7, 3, DST_TEXT));
    }
    if (select_borrowed) CHECK(SelectObject(dc, borrowed) != NULL);
    if (raise_callback) RaiseException(DRAW_EXCEPTION, 0, 0, NULL);
    CHECK(PatBlt(dc, 0, 0, width, height, BLACKNESS));
    return FALSE; /* XP preserves the callback result in both drawing paths. */
}
static void check_icon_size(void)
{
    BYTE mask[12] = {0}, colors[24] = {0};
    HICON icon = CreateIcon(GetModuleHandleW(NULL), 2, 3, 1, 32, mask, colors);
    int width = -1, height = -1;
    CHECK(icon != NULL);
    if (!icon) return;
    CHECK(wow_control_icon_size(icon, 0, &width, &height));
    CHECK(width == 2 && height == 6);
    width = height = -1;
    CHECK(!wow_control_icon_size(icon, 1, &width, &height));
    CHECK(GetLastError() == ERROR_INVALID_PARAMETER && width == -1 && height == -1);
    CHECK(!wow_control_icon_size(icon, 0, NULL, &height));
    CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
    DestroyIcon(icon);
}

#pragma comment(linker, "/alternatename:_wow_original_DrawStateW@40=_DrawStateW@40")
BOOL WINAPI wow_original_DrawStateW(HDC, HBRUSH, DRAWSTATEPROC, LPARAM, WPARAM, int, int, int, int, UINT);

typedef struct concurrent_draw {
    HANDLE entered, release;
    wow_control_draw_context *context;
    BOOL restored;
} concurrent_draw;

static BOOL CALLBACK concurrent_paint(HDC dc, LPARAM data, WPARAM parameter, int width, int height)
{
    concurrent_draw *draw = (concurrent_draw *)data;
    (void)dc; (void)parameter; (void)width; (void)height;
    draw->context = wow_control_draw_current;
    SetEvent(draw->entered);
    if (WaitForSingleObject(draw->release, 10000) != WAIT_OBJECT_0) return FALSE;
    draw->restored = wow_control_draw_current == draw->context;
    return TRUE;
}

static DWORD WINAPI concurrent_thread(PVOID argument)
{
    concurrent_draw *draw = argument;
    wow_edit_context context = {0};
    HDC dc = CreateCompatibleDC(NULL);
    BOOL result;
    if (!dc) return 1;
    context.screen.BitCount = 32;
    wow_edit_current = &context;
    result = wow_control_draw_state(dc, NULL, concurrent_paint, (LPARAM)draw,
        0, 0, 0, 3, 3, DST_COMPLEX | DSS_DISABLED);
    DeleteDC(dc);
    wow_edit_current = NULL;
    return !result || !draw->restored || wow_control_draw_current != NULL;
}

static void check_concurrent_draw(void)
{
    concurrent_draw draw[2] = {0};
    HANDLE threads[2] = {0}, entered[2], release;
    DWORD result;
    unsigned i;
    release = CreateEventW(NULL, TRUE, FALSE, NULL);
    CHECK(release != NULL);
    if (!release) return;
    for (i = 0; i != 2; ++i) {
        entered[i] = draw[i].entered = CreateEventW(NULL, TRUE, FALSE, NULL);
        draw[i].release = release;
        CHECK(entered[i] != NULL);
        if (entered[i]) threads[i] = CreateThread(NULL, 0, concurrent_thread, &draw[i], 0, NULL);
        CHECK(threads[i] != NULL);
    }
    CHECK(WaitForMultipleObjects(2, entered, TRUE, 10000) == WAIT_OBJECT_0);
    CHECK(draw[0].context && draw[1].context && draw[0].context != draw[1].context);
    CHECK(!wow_control_draw_current);
    SetEvent(release);
    for (i = 0; i != 2; ++i) {
        if (threads[i]) {
            CHECK(WaitForSingleObject(threads[i], 10000) == WAIT_OBJECT_0);
            CHECK(GetExitCodeThread(threads[i], &result) && result == 0);
            CloseHandle(threads[i]);
        }
        if (entered[i]) CloseHandle(entered[i]);
    }
    CloseHandle(release);
}

static void measure_draw(HDC dc)
{
    unsigned mode, sample, n;
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    for (mode = 0; mode < 2; ++mode) for (sample = 0; sample < 9; ++sample) {
        dc_calls = bitmap_calls = 0;
        QueryPerformanceCounter(&start);
        for (n = 0; n < 1000; ++n)
            CHECK(wow_control_draw_state(dc, NULL, NULL, (LPARAM)L"Draw", 4,
                0, 0, 30, 20, DST_TEXT | (mode ? DSS_DISABLED : 0)));
        GdiFlush(); QueryPerformanceCounter(&end);
        printf("draw mode=%u sample=%u calls=1000 dc=%u initial_bitmap=%u us=%.3f\n",
            mode, sample, dc_calls, bitmap_calls,
            (double)(end.QuadPart-start.QuadPart)*1e6/frequency.QuadPart);
    }
}
int __cdecl main(int argc, char **argv)
{
    if (!wow_button_resources_bind(wow_original_button_resources())) return 3;
    wow_edit_context context = {0};
    HDC screen = GetDC(NULL), dc = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, 80, 40);
    HGDIOBJ previous = SelectObject(dc, bitmap);
    POINT viewport;
    DWORD before, after;
    unsigned i;
    BOOL caught;
    BITMAP info;
    CHECK(wow_control_draw_bind(wow_original_DrawStateW));
    CHECK(screen && dc && bitmap && previous && previous != HGDI_ERROR);
    ReleaseDC(NULL, screen);
    context.screen.BitCount = 32;
    wow_edit_current = &context;
    if (argc > 1 && !strcmp(argv[1], "--bench")) { measure_draw(dc); return failures ? 1 : 0; }
    check_tab_text(dc, &context);
    borrowed = CreateBitmap(40, 40, 1, 1, NULL);
    CHECK(borrowed != NULL);
    CHECK(SetViewportOrgEx(dc, 3, 4, NULL));
    check_origin = TRUE;
    CHECK(!wow_control_draw_state(dc, NULL, paint, 0, 0, 11, 12, 7, 3, DST_COMPLEX));
    check_origin = FALSE;
    CHECK(GetViewportOrgEx(dc, &viewport) && viewport.x == 3 && viewport.y == 4);
    CHECK(!wow_control_draw_current);
    nested = TRUE;
    CHECK(!wow_control_draw_state(dc, NULL, paint, 0, 0, 1, 2, 7, 3, DST_COMPLEX));
    CHECK(!nested && !wow_control_draw_current);
    /* XP MONO path preserves the callback's FALSE result. */
    CHECK(!wow_control_draw_state(dc, NULL, paint, 0, 0, 1, 2, 7, 3, DST_COMPLEX | DSS_UNION));
    CHECK(unions == 1);
    for (i = 0; i < 2; ++i) {
        raise_callback = TRUE;
        select_borrowed = i != 0;
        caught = FALSE;
        __try { (void)wow_control_draw_state(dc, NULL, paint, 0, 0, 5, 6, 17, 11,
            DST_COMPLEX | (i ? DSS_DISABLED : 0)); }
        __except (GetExceptionCode() == DRAW_EXCEPTION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { caught = TRUE; }
        CHECK(caught && !wow_control_draw_current);
        CHECK(GetViewportOrgEx(dc, &viewport) && viewport.x == 3 && viewport.y == 4);
        CHECK(GetObjectW(borrowed, sizeof(info), &info) == sizeof(info));
    }
    raise_callback = select_borrowed = FALSE;
    /* Warm existing process-lifetime brushes before measuring scoped handles. */
    before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (i = 0; i < 20; ++i)
        CHECK(!wow_control_draw_state(dc, NULL, paint, 0, 0, 1, 2, 31, 13,
            DST_COMPLEX | DSS_DISABLED));
    GdiFlush();
    after = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    CHECK(before == after && !wow_control_draw_current);
    for (i = 1; i <= 2; ++i) {
        dc_calls = 0; dc_failure = i;
        CHECK(!wow_control_draw_state(dc, NULL, NULL, (LPARAM)borrowed, 0, 1, 2, 7, 3, DST_BITMAP));
        CHECK(GetLastError() == ERROR_NOT_ENOUGH_MEMORY && !wow_control_draw_current);
        dc_failure = 0;
        GdiFlush();
        CHECK(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == after);
    }
    for (i = 1; i <= 2; ++i) {
        select_calls = 0; select_failure = i; failed_bitmap = NULL;
        CHECK(!wow_control_draw_state(dc, NULL, paint, 0, 0, 1, 2, 31, 13,
            DST_COMPLEX | DSS_DISABLED));
        CHECK(select_calls == 1 && failed_bitmap && !wow_control_draw_current);
        GdiFlush(); /* Complete the batched DeleteObject before querying its handle. */
        CHECK(GetObjectW(failed_bitmap, sizeof(info), &info) == 0);
        select_failure = 0;
        GdiFlush();
        CHECK(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == after);
    }
    check_concurrent_draw();
    CHECK(wow_control_draw_state(dc, NULL, NULL, (LPARAM)L"A&B", 3, 0, 0, 20, 20, DST_PREFIXTEXT));
    CHECK(!wow_control_draw_state(dc, NULL, NULL, 0, 0, 0, 0, 1, 1, 5));
    CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
    wow_edit_current = NULL;
    CHECK(!wow_control_draw_state(dc, NULL, paint, 0, 0, 0, 0, 1, 1, DST_COMPLEX));
    CHECK(GetLastError() == ERROR_INVALID_STATE && !wow_control_draw_current);
    SelectObject(dc, previous);
    DeleteDC(dc);
    DeleteObject(bitmap);
    DeleteObject(borrowed);
    check_icon_size();
    printf("control_draw_state_failures=%u\n", failures);
    return failures ? 1 : 0;
}
