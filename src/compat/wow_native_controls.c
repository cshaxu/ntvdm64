#include "include/wow_native_controls.h"
#include <stddef.h>
#include "include/wow_user_failure.h"

/* ADAPTER-WOW-057. Native USER and GDI leaves shared by WOW controls. */
typedef int (WINAPI *char_dimensions_fn)(HDC, TEXTMETRICW *, LPINT);
typedef int (WINAPI *text_face_alias_fn)(HDC, int, LPWSTR);
typedef BOOL (WINAPI *poly_pat_blt_fn)(HDC, DWORD, struct _POLYPATBLT *, DWORD, DWORD);
typedef DWORD (WINAPI *get_cpd_fn)(HWND, DWORD, DWORD);
typedef VOID (WINAPI *window_state_fn)(HWND, UINT);
typedef BOOL (WINAPI *fill_window_fn)(HWND, HWND, HDC, HBRUSH);
typedef BOOL (WINAPI *def_set_text_fn)(HWND, const wow_native_text_descriptor *);

typedef struct control_native_exports {
    char_dimensions_fn char_dimensions;
    text_face_alias_fn text_face_alias;
    poly_pat_blt_fn poly_pat_blt;
    get_cpd_fn get_cpd;
    window_state_fn set_window_state;
    window_state_fn clear_window_state;
    fill_window_fn fill_window;
    def_set_text_fn def_set_text;
} control_native_exports;

C_ASSERT(sizeof(void *) == 4);

static INIT_ONCE exports_once = INIT_ONCE_STATIC_INIT;
static control_native_exports exports;

static BOOL CALLBACK resolve_exports(PINIT_ONCE once, PVOID parameter,
    PVOID *context)
{
    control_native_exports candidate = {0};
    HMODULE gdi = GetModuleHandleW(L"gdi32.dll");
    HMODULE user = GetModuleHandleW(L"win32u.dll");
    (void)once; (void)parameter; (void)context;
    /* WOW32 imports GDI/USER. Borrow their loaded system dependencies;
     * never search CWD/PATH or load an alternate DLL on export failure. */
    if (!gdi || !user) {
        SetLastError(ERROR_MOD_NOT_FOUND);
        return FALSE;
    }
    candidate.char_dimensions = (char_dimensions_fn)GetProcAddress(gdi,
        "GdiGetCharDimensions");
    candidate.text_face_alias = (text_face_alias_fn)GetProcAddress(gdi,
        "GetTextFaceAliasW");
    candidate.poly_pat_blt = (poly_pat_blt_fn)GetProcAddress(gdi, "PolyPatBlt");
    candidate.get_cpd = (get_cpd_fn)GetProcAddress(user, "NtUserGetCPD");
    candidate.set_window_state = (window_state_fn)GetProcAddress(user,
        "NtUserSetWindowState");
    candidate.clear_window_state = (window_state_fn)GetProcAddress(user,
        "NtUserClearWindowState");
    candidate.fill_window = (fill_window_fn)GetProcAddress(user, "NtUserFillWindow");
    candidate.def_set_text = (def_set_text_fn)GetProcAddress(user, "NtUserDefSetText");
    /* Independent typed leaves share resolution, not availability. */
    if (!candidate.char_dimensions) OutputDebugStringA("WOW native service unavailable: GdiGetCharDimensions\n");
    if (!candidate.text_face_alias) OutputDebugStringA("WOW native service unavailable: GetTextFaceAliasW\n");
    if (!candidate.poly_pat_blt) OutputDebugStringA("WOW native service unavailable: PolyPatBlt\n");
    if (!candidate.get_cpd) OutputDebugStringA("WOW native service unavailable: NtUserGetCPD\n");
    if (!candidate.set_window_state) OutputDebugStringA("WOW native service unavailable: NtUserSetWindowState\n");
    if (!candidate.clear_window_state) OutputDebugStringA("WOW native service unavailable: NtUserClearWindowState\n");
    if (!candidate.fill_window) OutputDebugStringA("WOW native service unavailable: NtUserFillWindow\n");
    if (!candidate.def_set_text) OutputDebugStringA("WOW native service unavailable: NtUserDefSetText\n");
    exports = candidate;
    return TRUE;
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
    if (service < WOW_CONTROL_CHAR_DIMENSIONS || service > WOW_CONTROL_DEF_SET_TEXT) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (!InitOnceExecuteOnce(&exports_once, resolve_exports, NULL, NULL))
        return FALSE;
    switch (service) {
    case WOW_CONTROL_CHAR_DIMENSIONS: available = exports.char_dimensions != NULL; break;
    case WOW_CONTROL_TEXT_FACE_ALIAS: available = exports.text_face_alias != NULL; break;
    case WOW_CONTROL_POLY_PAT_BLT: available = exports.poly_pat_blt != NULL; break;
    case WOW_CONTROL_GET_CPD: available = exports.get_cpd != NULL; break;
    case WOW_CONTROL_SET_WINDOW_STATE: available = exports.set_window_state != NULL; break;
    case WOW_CONTROL_CLEAR_WINDOW_STATE: available = exports.clear_window_state != NULL; break;
    case WOW_CONTROL_FILL_WINDOW: available = exports.fill_window != NULL; break;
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

BOOL WINAPI wow_edit_native_NtUserFillWindow(HWND brush_window, HWND paint_window,
    HDC dc, HBRUSH brush)
{
    if (!wow_control_native_ready(WOW_CONTROL_FILL_WINDOW)) return FALSE;
    return exports.fill_window(brush_window, paint_window, dc, brush);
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
