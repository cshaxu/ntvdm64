/* Exercise production scope cleanup without raising through native USER32. */
#include <windows.h>
unsigned wow_dialog_throw_dispatch,wow_dialog_dispatch_exceptions;
static LRESULT WINAPI dispatch_fault(HWND w, UINT m, WPARAM a, LPARAM b)
{
    if(wow_dialog_throw_dispatch){
        wow_dialog_throw_dispatch=0;++wow_dialog_dispatch_exceptions;
        SetLastError(0x44730012);RaiseException(0xe0420059,0,0,NULL);
    }
    return DefDlgProcA(w,m,a,b);
}
#define DefDlgProcA dispatch_fault
#include "compat/wow_dialog_finalization_binding.c"
#undef DefDlgProcA
