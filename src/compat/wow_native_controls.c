#include "include/wow_native_controls.h"
#include <stddef.h>
#include "include/wow_user_failure.h"

/* ADAPTER-WOW-057: the original editor remains the algorithm owner. These
 * private services are owned by the installed USER/GDI, not reimplemented
 * from kernel source. Exact source/PE ABI evidence and the grouped acceptance
 * contract are recorded in m0-t447-s3-control-source-audit.md.
 *
 * The staged build selects these leaves; complete original creation/storage/
 * dispatch/retirement and grouped acceptance are still required for delivery. */
typedef DWORD (WINAPI *layout_width_fn)(HDC, LONG, DWORD);
typedef UINT (WINAPI *font_assoc_fn)(void);
typedef DWORD (WINAPI *code_page_fn)(HDC);
typedef BOOL (WINAPI *validate_gdi_fn)(HANDLE);
typedef int (WINAPI *char_dimensions_fn)(HDC, TEXTMETRICW *, LPINT);
typedef int (WINAPI *text_face_alias_fn)(HDC, int, LPWSTR);
typedef BOOL (WINAPI *char_width_fn)(HDC, struct _CHWIDTHINFO *);
typedef BOOL (WINAPI *poly_pat_blt_fn)(HDC, DWORD, struct _POLYPATBLT *, DWORD, DWORD);
/* Current x86 NtUserSetSystemTimer has THREE arguments, unlike NT4's four.
 * Never cast the installed entry to the original four-argument declaration. */
typedef UINT (WINAPI *system_timer_fn)(HWND, UINT, DWORD);
typedef BOOL (WINAPI *kill_system_timer_fn)(HWND, UINT);
typedef DWORD (WINAPI *get_cpd_fn)(HWND, DWORD, DWORD);
typedef VOID (WINAPI *window_state_fn)(HWND, UINT);
typedef VOID (WINAPI *alter_window_style_fn)(HWND, DWORD, DWORD);
typedef BOOL (WINAPI *fill_window_fn)(HWND, HWND, HDC, HBRUSH);
typedef HBRUSH (WINAPI *control_color_fn)(HWND, HWND, HDC, UINT);
typedef BOOL (WINAPI *def_set_text_fn)(HWND, const wow_native_text_descriptor *);

typedef VOID (WINAPI *hide_cursor_fn)(void);
typedef BOOL (WINAPI *reader_mode_fn)(HWND);

typedef struct edit_native_exports {
    hide_cursor_fn hide_cursor;
    reader_mode_fn reader_mode;
    char_dimensions_fn char_dimensions;
    code_page_fn code_page;
    font_assoc_fn font_assoc;
    validate_gdi_fn validate_gdi;
    text_face_alias_fn text_face_alias;
    char_width_fn char_width;
    poly_pat_blt_fn poly_pat_blt;
    layout_width_fn layout_width;
    system_timer_fn system_timer;
    kill_system_timer_fn kill_system_timer;
    get_cpd_fn get_cpd;
    window_state_fn set_window_state;
    window_state_fn clear_window_state;
    alter_window_style_fn alter_window_style;
    fill_window_fn fill_window;
    control_color_fn control_color;
    def_set_text_fn def_set_text;
} edit_native_exports;

C_ASSERT(sizeof(void *) == 4);

static INIT_ONCE exports_once = INIT_ONCE_STATIC_INIT;
static edit_native_exports exports;

static BOOL CALLBACK resolve_exports(PINIT_ONCE once, PVOID parameter,
    PVOID *context)
{
    edit_native_exports candidate = {0};
    HMODULE gdi = GetModuleHandleW(L"gdi32.dll");
    HMODULE user = GetModuleHandleW(L"win32u.dll");
    HMODULE client = GetModuleHandleW(L"user32.dll");
    (void)once; (void)parameter; (void)context;
    /* WOW32 imports GDI/USER. Borrow their loaded system dependencies;
     * never search CWD/PATH or load an alternate DLL on export failure. */
    if (!gdi || !user || !client) {
        SetLastError(ERROR_MOD_NOT_FOUND);
        return FALSE;
    }
    candidate.reader_mode = (reader_mode_fn)GetProcAddress(client, "EnterReaderModeHelper");
    candidate.hide_cursor = (hide_cursor_fn)GetProcAddress(user, "NtUserHideCursorNoCapture");
    candidate.char_dimensions = (char_dimensions_fn)GetProcAddress(gdi,
        "GdiGetCharDimensions");
    candidate.font_assoc = (font_assoc_fn)GetProcAddress(gdi, "QueryFontAssocStatus");
    candidate.code_page = (code_page_fn)GetProcAddress(gdi, "GdiGetCodePage");
    candidate.validate_gdi = (validate_gdi_fn)GetProcAddress(gdi, "GdiValidateHandle");
    candidate.text_face_alias = (text_face_alias_fn)GetProcAddress(gdi,
        "GetTextFaceAliasW");
    candidate.char_width = (char_width_fn)GetProcAddress(gdi,
        "GetCharWidthInfo");
    candidate.layout_width = (layout_width_fn)GetProcAddress(gdi, "SetLayoutWidth");
    candidate.poly_pat_blt = (poly_pat_blt_fn)GetProcAddress(gdi, "PolyPatBlt");
    candidate.system_timer = (system_timer_fn)GetProcAddress(user,
        "NtUserSetSystemTimer");
    candidate.kill_system_timer = (kill_system_timer_fn)GetProcAddress(user,
        "NtUserKillSystemTimer");
    candidate.get_cpd = (get_cpd_fn)GetProcAddress(user, "NtUserGetCPD");
    candidate.set_window_state = (window_state_fn)GetProcAddress(user,
        "NtUserSetWindowState");
    candidate.clear_window_state = (window_state_fn)GetProcAddress(user,
        "NtUserClearWindowState");
    candidate.alter_window_style = (alter_window_style_fn)GetProcAddress(user,
        "NtUserAlterWindowStyle");
    candidate.fill_window = (fill_window_fn)GetProcAddress(user, "NtUserFillWindow");
    candidate.control_color = (control_color_fn)GetProcAddress(user, "NtUserGetControlColor");
    candidate.def_set_text = (def_set_text_fn)GetProcAddress(user, "NtUserDefSetText");
    /* Independent typed leaves share resolution, not availability. */
    if (!candidate.reader_mode) OutputDebugStringA("WOW native service unavailable: EnterReaderModeHelper\n");
    if (!candidate.hide_cursor) OutputDebugStringA("WOW native service unavailable: NtUserHideCursorNoCapture\n");
    if (!candidate.char_dimensions) OutputDebugStringA("WOW native service unavailable: GdiGetCharDimensions\n");
    if (!candidate.font_assoc) OutputDebugStringA("WOW native service unavailable: QueryFontAssocStatus\n");
    if (!candidate.code_page) OutputDebugStringA("WOW native service unavailable: GdiGetCodePage\n");
    if (!candidate.validate_gdi) OutputDebugStringA("WOW native service unavailable: GdiValidateHandle\n");
    if (!candidate.text_face_alias) OutputDebugStringA("WOW native service unavailable: GetTextFaceAliasW\n");
    if (!candidate.char_width) OutputDebugStringA("WOW native service unavailable: GetCharWidthInfo\n");
    if (!candidate.layout_width) OutputDebugStringA("WOW native service unavailable: SetLayoutWidth\n");
    if (!candidate.poly_pat_blt) OutputDebugStringA("WOW native service unavailable: PolyPatBlt\n");
    if (!candidate.system_timer) OutputDebugStringA("WOW native service unavailable: NtUserSetSystemTimer\n");
    if (!candidate.kill_system_timer) OutputDebugStringA("WOW native service unavailable: NtUserKillSystemTimer\n");
    if (!candidate.get_cpd) OutputDebugStringA("WOW native service unavailable: NtUserGetCPD\n");
    if (!candidate.set_window_state) OutputDebugStringA("WOW native service unavailable: NtUserSetWindowState\n");
    if (!candidate.clear_window_state) OutputDebugStringA("WOW native service unavailable: NtUserClearWindowState\n");
    if (!candidate.alter_window_style) OutputDebugStringA("WOW native service unavailable: NtUserAlterWindowStyle\n");
    if (!candidate.fill_window) OutputDebugStringA("WOW native service unavailable: NtUserFillWindow\n");
    if (!candidate.control_color) OutputDebugStringA("WOW native service unavailable: NtUserGetControlColor\n");
    if (!candidate.def_set_text) OutputDebugStringA("WOW native service unavailable: NtUserDefSetText\n");
    exports = candidate;
    return TRUE;
}

DWORD WINAPI wow_edit_native_SetLayoutWidth(HDC dc, LONG width, DWORD layout)
{
    if (!wow_control_native_ready(WOW_CONTROL_LAYOUT_WIDTH)) return GDI_ERROR;
    return exports.layout_width(dc, width, layout);
}

BOOL WINAPI wow_native_set_window_text(HWND window,
    const wow_native_text_descriptor *text)
{
    if (!wow_control_native_ready(WOW_CONTROL_DEF_SET_TEXT)) return FALSE;
    return exports.def_set_text(window, text);
}

BOOL WINAPI wow_control_native_ready(wow_control_native_service service)
{
    BOOL available;
    DWORD error = GetLastError();
    if (service < WOW_CONTROL_READER_MODE || service > WOW_CONTROL_DEF_SET_TEXT) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (!InitOnceExecuteOnce(&exports_once, resolve_exports, NULL, NULL))
        return FALSE;
    switch (service) {
    case WOW_CONTROL_READER_MODE: available = exports.reader_mode != NULL; break;
    case WOW_CONTROL_HIDE_CURSOR: available = exports.hide_cursor != NULL; break;
    case WOW_CONTROL_CHAR_DIMENSIONS: available = exports.char_dimensions != NULL; break;
    case WOW_CONTROL_FONT_ASSOC: available = exports.font_assoc != NULL; break;
    case WOW_CONTROL_CODE_PAGE: available = exports.code_page != NULL; break;
    case WOW_CONTROL_VALIDATE_GDI: available = exports.validate_gdi != NULL; break;
    case WOW_CONTROL_TEXT_FACE_ALIAS: available = exports.text_face_alias != NULL; break;
    case WOW_CONTROL_CHAR_WIDTH: available = exports.char_width != NULL; break;
    case WOW_CONTROL_LAYOUT_WIDTH: available = exports.layout_width != NULL; break;
    case WOW_CONTROL_POLY_PAT_BLT: available = exports.poly_pat_blt != NULL; break;
    case WOW_CONTROL_SYSTEM_TIMER: available = exports.system_timer != NULL; break;
    case WOW_CONTROL_KILL_SYSTEM_TIMER: available = exports.kill_system_timer != NULL; break;
    case WOW_CONTROL_GET_CPD: available = exports.get_cpd != NULL; break;
    case WOW_CONTROL_SET_WINDOW_STATE: available = exports.set_window_state != NULL; break;
    case WOW_CONTROL_CLEAR_WINDOW_STATE: available = exports.clear_window_state != NULL; break;
    case WOW_CONTROL_ALTER_WINDOW_STYLE: available = exports.alter_window_style != NULL; break;
    case WOW_CONTROL_FILL_WINDOW: available = exports.fill_window != NULL; break;
    case WOW_CONTROL_CONTROL_COLOR: available = exports.control_color != NULL; break;
    default: available = exports.def_set_text != NULL; break;
    }
    if (!available) { SetLastError(ERROR_PROC_NOT_FOUND); return FALSE; }
    SetLastError(error);
    return TRUE;
}

int WINAPI wow_edit_native_GdiGetCharDimensions(HDC dc, TEXTMETRICW *metrics,
    LPINT height)
{
    if (!wow_control_native_ready(WOW_CONTROL_CHAR_DIMENSIONS)) return 0;
    return exports.char_dimensions(dc, metrics, height);
}

int WINAPI wow_edit_native_GetTextFaceAliasW(HDC dc, int count, LPWSTR face)
{
    if (!wow_control_native_ready(WOW_CONTROL_TEXT_FACE_ALIAS)) return 0;
    return exports.text_face_alias(dc, count, face);
}

BOOL WINAPI wow_edit_native_GetCharWidthInfo(HDC dc, struct _CHWIDTHINFO * widths)
{
    if (!wow_control_native_ready(WOW_CONTROL_CHAR_WIDTH)) return FALSE;
    return exports.char_width(dc, widths);
}

BOOL WINAPI wow_edit_native_PolyPatBlt(HDC dc, DWORD operation,
    struct _POLYPATBLT * rectangles, DWORD count, DWORD mode)
{
    /* The selected x86 producer's GDI record is four LONGs plus a
     * 32-bit brush/color union (20 bytes). Installed WOW64 GDI consumes
     * four LONGs plus a kernel-width union (24 bytes). Never pass the
     * producer array directly across that stride boundary. */
    typedef struct native_poly_record { LONG x,y,cx,cy; ULONGLONG brush_color; } native_poly_record;
    native_poly_record local[8], *converted=local;
    BOOL wow64=FALSE,result;DWORD error,saved=GetLastError();ULONG i;
    C_ASSERT(sizeof(native_poly_record)==24);
    if (!wow_control_native_ready(WOW_CONTROL_POLY_PAT_BLT)) return FALSE;
    if(!IsWow64Process(GetCurrentProcess(),&wow64))return FALSE;
    if(!wow64 || !count || !rectangles)return exports.poly_pat_blt(dc,operation,rectangles,count,mode);
    if(count>MAXDWORD/sizeof(*converted)){SetLastError(ERROR_ARITHMETIC_OVERFLOW);return FALSE;}
    if(count>ARRAYSIZE(local)) {
        converted=HeapAlloc(GetProcessHeap(),0,count*sizeof(*converted));
        if(!converted){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
    }
    for(i=0;i<count;i++) {
        ULONG value;const BYTE *source=(const BYTE*)rectangles+i*20u;
        CopyMemory(&converted[i],source,16u);CopyMemory(&value,source+16u,4u);
        converted[i].brush_color=mode==0 ? (ULONGLONG)(LONGLONG)(LONG)value : (ULONGLONG)value;
    }
    SetLastError(saved);
    result=exports.poly_pat_blt(dc,operation,(struct _POLYPATBLT*)converted,count,mode);
    error=GetLastError();if(converted!=local)HeapFree(GetProcessHeap(),0,converted);
    SetLastError(error);return result;
}

UINT WINAPI wow_edit_native_NtUserSetSystemTimer(HWND window, UINT id,
    DWORD interval, WNDPROC callback)
{
    if (callback) {
        SetLastError(ERROR_NOT_SUPPORTED);
        return 0;
    }
    if (!wow_control_native_ready(WOW_CONTROL_SYSTEM_TIMER)) return 0;
    return exports.system_timer(window, id, interval);
}

BOOL WINAPI wow_edit_native_NtUserKillSystemTimer(HWND window, UINT id)
{
    if (!wow_control_native_ready(WOW_CONTROL_KILL_SYSTEM_TIMER)) return FALSE;
    return exports.kill_system_timer(window, id);
}

DWORD WINAPI wow_edit_native_NtUserGetCPD(HWND window, DWORD options,
    DWORD procedure)
{
    if (!wow_control_native_ready(WOW_CONTROL_GET_CPD)) return 0;
    return exports.get_cpd(window, options, procedure);
}

VOID WINAPI wow_edit_native_NtUserSetWindowState(HWND window, UINT flags)
{
    if (!wow_control_native_ready(WOW_CONTROL_SET_WINDOW_STATE))
        wow_user_native_call_failed("NtUserSetWindowState", GetLastError());
    exports.set_window_state(window, flags);
}

VOID WINAPI wow_edit_native_NtUserClearWindowState(HWND window, UINT flags)
{
    if (!wow_control_native_ready(WOW_CONTROL_CLEAR_WINDOW_STATE))
        wow_user_native_call_failed("NtUserClearWindowState", GetLastError());
    exports.clear_window_state(window, flags);
}

VOID WINAPI wow_edit_native_NtUserAlterWindowStyle(HWND window, DWORD mask,
    DWORD flags)
{
    if (!wow_control_native_ready(WOW_CONTROL_ALTER_WINDOW_STYLE))
        wow_user_native_call_failed("NtUserAlterWindowStyle", GetLastError());
    exports.alter_window_style(window, mask, flags);
}

BOOL WINAPI wow_edit_native_NtUserFillWindow(HWND brush_window, HWND paint_window,
    HDC dc, HBRUSH brush)
{
    if (!wow_control_native_ready(WOW_CONTROL_FILL_WINDOW)) return FALSE;
    return exports.fill_window(brush_window, paint_window, dc, brush);
}

/* ADAPTER-WOW-068: native brush validation/fallback; original code selects
 * the explicit recipient. The caller owns WOW callout permission. */
HBRUSH WINAPI wow_edit_native_NtUserGetControlColor(HWND parent, HWND control,
    HDC dc, UINT message)
{
    if (!wow_control_native_ready(WOW_CONTROL_CONTROL_COLOR)) return NULL;
    return exports.control_color(parent, control, dc, message);
}

/* DIVERGENCE(ADAPTER-WIN32-056): OpenNT's GdiCleanCacheDC validates a private
 * local-DC tag, then returns TRUE without mutating the DC; its own source
 * calls out that a server-side cleanup would be preferable.  WOW calls it
 * only before the existing public GdiFlush.  Modern public HDCs do not expose
 * that private tag, so preserve the reached successful no-state direction. */
BOOL GdiCleanCacheDC(HDC device_context)
{
    UNREFERENCED_PARAMETER(device_context);
    return TRUE;
}

DWORD WINAPI wow_edit_native_GdiGetCodePage(HDC dc)
{
    if (!wow_control_native_ready(WOW_CONTROL_CODE_PAGE)) return 0;
    return exports.code_page(dc);
}

BOOL WINAPI wow_edit_native_GdiValidateHandle(HANDLE object)
{
    if (!wow_control_native_ready(WOW_CONTROL_VALIDATE_GDI)) return FALSE;
    return exports.validate_gdi(object);
}

UINT WINAPI wow_edit_native_QueryFontAssocStatus(void)
{
    if (!wow_control_native_ready(WOW_CONTROL_FONT_ASSOC)) return 0;
    return exports.font_assoc();
}

VOID WINAPI wow_edit_native_HideCursorNoCapture(void)
{
    if (!wow_control_native_ready(WOW_CONTROL_HIDE_CURSOR))
        wow_user_native_call_failed("NtUserHideCursorNoCapture", GetLastError());
    exports.hide_cursor();
}

BOOL WINAPI wow_edit_native_EnterReaderModeHelper(HWND window)
{
    if (!wow_control_native_ready(WOW_CONTROL_READER_MODE)) return FALSE;
    return exports.reader_mode(window);
}
