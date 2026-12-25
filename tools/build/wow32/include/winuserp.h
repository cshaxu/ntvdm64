/*
 * Source-shaped include boundary for the historical private USER header.
 *
 * DIVERGENCE(ADAPTER-WIN32-022): the complete NT4 winuserp.h belongs to the
 * USER product shell and redeclares private, non-public UI contracts.  The
 * selected original SoftPC nt_event.c reaches no declaration from that file:
 * its concrete input, console and window types come from its other original
 * headers and the modern public SDK.  Keep the include spelling buildable
 * without importing the private USER product shell or inventing a provider.
 */
#ifndef ADAPTER_MVDM_HOST_OUT_WIN32_WINUSERP_H
#define ADAPTER_MVDM_HOST_OUT_WIN32_WINUSERP_H

#include <windows.h>
#ifdef RC_INVOKED
#include "compat/include/wow_control_resource_abi.h"
#endif
#include "../../../../src/compat/wow/wow_gdi_alias_interface.h"
#include "non-mvdm/windows/core/w32inc/w32wow64.h"
/* Opaque NT activation-context pointer used by original USER declarations. */
typedef struct _ACTIVATION_CONTEXT *PACTIVATION_CONTEXT;

/* XP windows/published/winuser.w:466-478. The public SDK omits these
 * original private version predicates used by USER creation and dialogs. */
#define VERMAX          0x9900
#define VER50           0x0500
#define VER40           0x0400
#define VER31           0x030A
#define VER30           0x0300
#define Is500Compat(dwExpWinVer)  (LOWORD(dwExpWinVer) >= VER50)
#define Is400Compat(dwExpWinVer)  (LOWORD(dwExpWinVer) >= VER40)
#define Is310Compat(dwExpWinVer)  (LOWORD(dwExpWinVer) >= VER31)

/* XP SP1 private USER flags used by WOW32 drawing and menu thunks. */
#define WF_DIALOG_WINDOW 0x00010000
#define WS_EX_VALID40 (0x0000003fL | WS_EX_MDICHILD | WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE | \
    WS_EX_CONTEXTHELP | WS_EX_TOOLWINDOW | WS_EX_RIGHT | WS_EX_LEFT | WS_EX_RTLREADING | \
    WS_EX_LEFTSCROLLBAR | WS_EX_CONTROLPARENT | WS_EX_STATICEDGE | WS_EX_APPWINDOW)
#define DST_TYPEMASK    0x0007
/* XP public/internal/windows/inc/winuserp.h:255,499-521; selected
 * non-REDIRECTION source profile. These are constants, not host storage. */
#define GWLP_WOWWORDS (-1)
#define MFT_NONSTRING       0x00000904L
/* XP public/internal/windows/inc/winuserp.h:985; user.h verifies the
 * private menu flags do not overlap the public MNS range. */
#define MNS_LAST            0x04000000
/* XP winuserp.h:1255-1261 and 2289, shared declaration prerequisites. */
#define COLOR_ENDCOLORS         COMPAT_WOW_GDI_SYSTEM_COLOR_END
#define COLOR_MAX               (COLOR_ENDCOLORS+1)

#endif /* ADAPTER_MVDM_HOST_OUT_WIN32_WINUSERP_H */

/* Only the selected USER kernel slices need these declaration dependencies.
 * Ordinary WOW/FAX clients retain their original private header owners. */
#if (defined(WOW_ORIGINAL_TASK_ORDER) || defined(WOW_ORIGINAL_CLEANUP)) && !defined(WOW_USER_KERNEL_DECLARATIONS)
#define WOW_USER_KERNEL_DECLARATIONS
/* Original user.h:1165-1174 handle entry pointer. */
typedef struct _HANDLEENTRY *PHE;
/* Original ntuser/inc/user.h:59. Pointer-only USER declaration dependency;
 * no window layout or window-manager implementation is imported. */
typedef struct tagWND               *PWND;
/* Pointer-only forms of original user.h MENU,ITEM,HOOK tags
 * (definitions at1958-2011 and1471-1485);their layouts are not imported. */
typedef struct tagMENU *PMENU;
typedef struct tagITEM *PITEM;
typedef struct tagHOOK *PHOOK;
/* Pointer-only original USER class and scrollbar-info tags. */
typedef struct tagCLS *PCLS;
typedef struct tagSBINFO *PSBINFO;
/* Original user.h:767 callback declaration. */
typedef LRESULT (APIENTRY *WNDPROC_PWND)(PWND, UINT, WPARAM, LPARAM);
/* Original user.h:769 enumeration callback. */
typedef BOOL (APIENTRY *WNDENUMPROC_PWND)(PWND, LPARAM);

#ifdef WOW_ORIGINAL_CLEANUP
typedef struct tagSMS *PSMS;
#else
/* Original user.h:761 queue pointer without the cleanup input-group binding. */
typedef struct tagQ *PQ;
#endif

/* XP windows/core/w32inc/w32p.h:72-83. Retained kernel declaration,
 * not client/usercli.h's dummy TL and not an instantiated kernel lock. */
typedef struct _TL {
    struct _TL    *next;
    PVOID          pobj;
    PFREE_FUNCTION pfnFree;
} TL, * KPTR_MODIFIER PTL;
/* XP public/ddk/inc/ntddk.h:13627. */
#define EVENT_INCREMENT 1

/* XP ntosdef.h MODE is local to this USER view: SoftPC VGA has its own MODE. */
typedef enum _MODE {
    KernelMode,
    UserMode,
    MaximumMode
} MODE;

/* Original w32err.h retail diagnostics, when not supplied by the caller. */
#ifndef UserAssert
#define UserAssert(exp)
#endif
#ifndef RIPMSG0
#define RIPMSG0(flags, szFmt)
#endif
#ifndef TAGMSG0
#define TAGMSG0(flags, szFmt)
#endif
#ifndef TAGMSG1
#define TAGMSG1(flags, szFmt, p1)
#endif

typedef struct wow_task_order_state *PWOWPROCESSINFO;

/* XP user.h:2402; the selected XP/public SDK range includes both LL hooks. */
#define CWINHOOKS (WH_MAX - WH_MIN + 1)

#if !defined(WOW_ORIGINAL_TASK_ORDER)
/* Original w32p.h:96, pointer-only process declaration. */
typedef struct _W32PROCESS *PW32PROCESS;
typedef struct tagWOWTHREADINFO *PWOWTHREADINFO;
#endif

#endif /* selected USER kernel declarations */
