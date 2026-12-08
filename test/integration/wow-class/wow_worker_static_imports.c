#include <windows.h>

/* The production DLL imports these through ntvdm-wow32-provider.def:
 * call_ica_hw_interrupt = mvdm_public_ica_interrupt; ExpLdt = Ldt DATA.
 * This executable fixture statically links those same worker definitions.
 * Preserve the import address cell for original WOW32's dllimport data read;
 * do not allocate another LDT or replace an interrupt implementation. */
extern PVOID Ldt;
PVOID *_imp__ExpLdt = &Ldt;
#pragma comment(linker, "/alternatename:_call_ica_hw_interrupt@12=_mvdm_public_ica_interrupt@12")

/* In the product these callers import native USER32 from a separate module.
 * The combined EXE also contains original USER implementations with the same
 * public names. Preserve the native import cells rather than selecting those
 * original implementations or suppressing duplicate-symbol diagnostics. */
typedef INT_PTR (WINAPI *modal_a)(HINSTANCE, LPCSTR, HWND, DLGPROC, LPARAM);
typedef INT_PTR (WINAPI *modal_w)(HINSTANCE, LPCDLGTEMPLATEW, HWND, DLGPROC, LPARAM);
BOOL WINAPI wow_fixture_native_unicode(HWND window)
{
    typedef BOOL (WINAPI *native_unicode)(HWND);
    native_unicode call = (native_unicode)GetProcAddress(GetModuleHandleW(L"user32.dll"), "IsWindowUnicode");
    return call ? call(window) : FALSE;
}
INT_PTR WINAPI wow_fixture_native_modal_a(HINSTANCE module, LPCSTR name, HWND parent,
    DLGPROC procedure, LPARAM parameter)
{
    modal_a call = (modal_a)GetProcAddress(GetModuleHandleW(L"user32.dll"), "DialogBoxParamA");
    return call ? call(module, name, parent, procedure, parameter) : -1;
}
INT_PTR WINAPI wow_fixture_native_modal_w(HINSTANCE module, LPCDLGTEMPLATEW resource,
    HWND parent, DLGPROC procedure, LPARAM parameter)
{
    modal_w call = (modal_w)GetProcAddress(GetModuleHandleW(L"user32.dll"), "DialogBoxIndirectParamW");
    return call ? call(module, resource, parent, procedure, parameter) : -1;
}

/* The real-dialog fixture must create a host resource dialog, even when the
 * combined executable also links the recovered clres.c public entrypoint. */
HWND WINAPI wow_fixture_native_modeless_a(HINSTANCE module,
    LPCDLGTEMPLATEA resource, HWND parent, DLGPROC procedure, LPARAM parameter)
{
    typedef HWND (WINAPI *modeless_a)(HINSTANCE, LPCDLGTEMPLATEA, HWND, DLGPROC, LPARAM);
    modeless_a call = (modeless_a)GetProcAddress(GetModuleHandleW(L"user32.dll"),
        "CreateDialogIndirectParamA");
    return call ? call(module, resource, parent, procedure, parameter) : NULL;
}
