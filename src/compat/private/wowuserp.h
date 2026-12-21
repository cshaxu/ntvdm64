#pragma once
typedef struct tagWW *PWW;
typedef struct tagWC *PWC;
typedef struct tagAPFNWOWHANDLERSOUT PFNWOWHANDLERSOUT;
/* Order is the index in the source-owned walias.c stdClasses array. */
enum {
    WOWCLASS_UNKNOWN, WOWCLASS_WIN16, WOWCLASS_BUTTON, WOWCLASS_COMBOBOX,
    WOWCLASS_EDIT, WOWCLASS_LISTBOX, WOWCLASS_MDICLIENT, WOWCLASS_SCROLLBAR,
    WOWCLASS_STATIC, WOWCLASS_DESKTOP, WOWCLASS_DIALOG, WOWCLASS_ICONTITLE,
    WOWCLASS_MENU, WOWCLASS_SWITCHWND, WOWCLASS_COMBOLBOX,
    WOWCLASS_MAX=WOWCLASS_COMBOLBOX
};
#define COLOR_ENDCOLORS WOW_GDI_SYSTEM_COLOR_END
#define WOWCLASS_NOTHUNK 255
#define WOW_WINDOW_PROC_TAG 0xc0000000u
#define IsWOWProc(x) (((DWORD)(x)&WOW_WINDOW_PROC_TAG)==WOW_WINDOW_PROC_TAG)
static __inline void wow_store_procedure(void *field,DWORD proc,BOOL encode)
{
    DWORD v=encode ? (proc&~0x60000u)|((proc&WOW_WINDOW_PROC_TAG)>>13)|WOW_WINDOW_PROC_TAG :
                     (proc&~WOW_WINDOW_PROC_TAG)|((proc&0x60000u)<<13)|0x60000u;
    memcpy(field,&v,sizeof(v));
}
#define MarkWOWProc(a,b) {wow_store_procedure(&(b),(DWORD)(a),TRUE);}
#define UnMarkWOWProc(a,b) {wow_store_procedure(&(b),(DWORD)(a),FALSE);}
#define DST_TYPEMASK 0x0007
#define LBCB_CARETOFF 0x01a4
#define MFT_NONSTRING (MFT_BITMAP|MFT_OWNERDRAW|MFT_SEPARATOR)
#define NOTHING
typedef ULONG_PTR KHANDLE;
typedef struct tagWW { DWORD style,ExStyle,state; KHANDLE hModule; WORD fnid,hMod16; } WW;
typedef struct tagWC { DWORD vpszMenu; WORD iClsExtra,hMod16; } WC;
#define CBEC_SETCOMBOFOCUS 0x166
#define CBEC_KILLCOMBOFOCUS 0x167
#define WM_WINHELP 0x0038
static __inline int MBToWCS(PCSTR src,int n,PWSTR *out,int capacity,BOOL allocate)
{
    if(!allocate)return MultiByteToWideChar(CP_ACP,0,src,n,*out,capacity);
    int len=MultiByteToWideChar(CP_ACP,0,src,n,NULL,0);
    *out=len?LocalAlloc(LMEM_FIXED,(SIZE_T)len*sizeof(WCHAR)):NULL;
    if(!*out)return 0;
    int result=MultiByteToWideChar(CP_ACP,0,src,n,*out,len);
    if(!result)*out=LocalFree(*out);
    return result;
}
WINUSERAPI BOOL WINAPI SetCursorContents(HCURSOR,HCURSOR);
typedef LONG (WINAPI *PFNWOWWNDPROCEX)(HWND,UINT,UINT,LONG,DWORD,PWW);
typedef BOOL (WINAPI *PFNWOWDLGPROCEX)(HWND,UINT,UINT,LONG,DWORD,PWW);
typedef DWORD (WINAPI *PFNW32ET)(UINT);
typedef struct {
    HANDLE (WINAPI *pfnLocalAlloc)(UINT,UINT,HANDLE);
    HANDLE (WINAPI *pfnLocalReAlloc)(HANDLE,UINT,UINT,HANDLE,PVOID*);
    LPSTR (WINAPI *pfnLocalLock)(HANDLE,HANDLE);
    BOOL (WINAPI *pfnLocalUnlock)(HANDLE,HANDLE);
    DWORD (WINAPI *pfnLocalSize)(HANDLE,HANDLE);
    HANDLE (WINAPI *pfnLocalFree)(HANDLE,HANDLE);
    ULONG (WINAPI *pfnGetExpWinVer)(HANDLE);
    WORD (WINAPI *pfn16GlobalAlloc)(UINT,DWORD);
    VOID (WINAPI *pfn16GlobalFree)(WORD);
    VOID (WINAPI *pfnEmptyCB)(void);
    HANDLE (WINAPI *pfnFindResourceEx)(HANDLE,LPCSTR,LPCSTR,WORD);
    HANDLE (WINAPI *pfnLoadResource)(HANDLE,HANDLE);
    BOOL (WINAPI *pfnFreeResource)(HANDLE,HANDLE);
    LPSTR (WINAPI *pfnLockResource)(HANDLE,HANDLE);
    BOOL (WINAPI *pfnUnlockResource)(HANDLE,HANDLE);
    DWORD (WINAPI *pfnSizeofResource)(HANDLE,HANDLE);
    PFNWOWWNDPROCEX pfnWowWndProcEx;
    PFNWOWDLGPROCEX pfnWowDlgProcEx;
    int (WINAPI *pfnWowEditNextWord)(LPSTR,int,int,int,DWORD);
    VOID (WINAPI *pfnWowCBStoreHandle)(WORD,WORD);
    WORD (WINAPI *pfnGetProcModule16)(DWORD);
    VOID (WINAPI *pfnWowMsgBoxIndirectCallback)(DWORD,LPHELPINFO);
    int (WINAPI *pfnWowIlstrsmp)(LPCWSTR,LPCWSTR);
    VOID (WINAPI *pfnWOWTellWOWThehDlg)(HWND);
    PVOID pfnWowTask16SchedNotify;
} PFNWOWHANDLERSIN,*APFNWOWHANDLERSIN;
struct tagAPFNWOWHANDLERSOUT {
    PWC (WINAPI *pfnGetClassWOWWords)(HINSTANCE,LPCSTR);
    VOID (WINAPI *pfnDirectedYield)(DWORD);
    VOID (WINAPI *pfnYieldTask)(void);
    BOOL (WINAPI *pfnInitTask)(DWORD,DWORD,DWORD,PCSTR,PCSTR,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD);
    VOID (WINAPI *pfnWOWCleanup)(HINSTANCE,DWORD);
    BOOL (WINAPI *pfnRegisterUserHungAppHandlers)(PFNW32ET,HANDLE);
    DWORD (WINAPI *pfnWowWaitForMsgAndEvent)(HANDLE);
    int (WINAPI *pfnGetMenuIndex)(HMENU,HMENU);
    ATOM (WINAPI *pfnRegisterClassWOWA)(const WNDCLASSA *,DWORD *);
    HANDLE (WINAPI *pfnServerLoadCreateCursorIcon)(HINSTANCE,LPSTR,DWORD,PCSTR,DWORD,PVOID,LPSTR,DWORD);
    HWND (WINAPI *pfnServerCreateDialog)(HINSTANCE,LPDLGTEMPLATE,DWORD,HWND,WNDPROC,LPARAM,DWORD);
    VOID (WINAPI *pfnFreeDDEData)(HANDLE,BOOL,BOOL);
    HMENU (WINAPI *pfnServerLoadCreateMenu)(HINSTANCE,LPSTR,PVOID,DWORD,BOOL);
    VOID (WINAPI *pfnFillWindow)(HWND,HWND,HDC,HBRUSH);
    HBITMAP (WINAPI *pfnWOWLoadBitmapA)(HINSTANCE,PCSTR,PVOID,DWORD);
    VOID (WINAPI *pfnWOWModuleUnload)(HANDLE);
    HWND (WINAPI *pfnWOWFindWindow)(LPCSTR,LPCSTR);
    UINT (WINAPI *pfnWowGetDefWindowProcBits)(PVOID,UINT);
    HWND (WINAPI *pfnCsCreateWindowEx)(DWORD,PCSTR,PCSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,PVOID,DWORD);
    HWND (WINAPI *pfnGetFullUserHandle)(WORD);
    DWORD dwBldInfo;
    int aiWowClass[WOWCLASS_MAX+1];
};
typedef PFNWOWHANDLERSOUT *APFNWOWHANDLERSOUT;
ULONG_PTR WINAPI UserRegisterWowHandlers(APFNWOWHANDLERSIN,APFNWOWHANDLERSOUT);
/* Internal class indices pair the build bridge's class vector with GetIClass. */
#define FNID_START 0x29a
enum {
    FNID_SCROLLBAR=FNID_START,FNID_ICONTITLE,FNID_MENU,FNID_DESKTOP,
    FNID_DEFWINDOWPROC,FNID_MESSAGEWND,FNID_SWITCH,FNID_BUTTON,
    FNID_COMBOBOX,FNID_COMBOLISTBOX,FNID_DIALOG,FNID_EDIT,FNID_LISTBOX,
    FNID_MDICLIENT,FNID_STATIC,FNID_END=FNID_STATIC
};
#include "compat/include/wow_user_borrow_scope.h"
#define GWL_WOWWORDS (-1)
#define GCL_WOWWORDS (-27)
#define GCL_WOWMENUNAME (-29)
#define WF_DIALOG_WINDOW 0x10000u
DWORD WINAPI wow_user_get_procedure(HWND,BOOL,BOOL*);
DWORD WINAPI wow_user_set_procedure(HWND,BOOL,DWORD,BOOL,BOOL*);
DWORD WINAPI wow_user_decode_procedure(DWORD,BOOL*);
LONG WINAPI wow_user_get_window_longA(HWND,int);
DWORD WINAPI wow_user_get_class_longA(HWND,int);
DWORD WINAPI wow_user_set_class_longA(HWND,int,LONG);
HWND WINAPI wow_user_create_dialog(HINSTANCE,LPDLGTEMPLATE,DWORD,HWND,WNDPROC,LPARAM,DWORD);
ATOM WINAPI wow_user_register_class(const WNDCLASSA *,DWORD *);
PWC WINAPI wow_user_class_words(HINSTANCE,LPCSTR);
VOID WINAPI wow_user_class_cleanup(HINSTANCE);
#define EWX_NOTIFY 0x00008000
#define WM_CLIENTSHUTDOWN 0x003b
#define MM_CALCSCROLL 0x003f
#define MN_FINDMENUWINDOWFROMPOINT 0x01eb
#define WS_EX_VALID40 0x000777ffu
#define CW_FLAGS_ANSI 1u
#define SWP_VALID 0x67ffu
