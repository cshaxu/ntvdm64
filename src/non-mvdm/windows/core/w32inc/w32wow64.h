/****************************** Module Header ******************************\
* Module Name: w32wow64.h
*
* Copyright (c) 1985 - 1999, Microsoft Corporation
*
* This header file contains macros used to access kernel mode data
* from user mode for wow64.
*
* History:
* 08-18-98 PeterHal     Created.
\***************************************************************************/

#ifndef _W32WOW64_
#define _W32WOW64_

#include "w32w64a.h"

/*
 * Pointers in shared memory need to be 64-bit for user32 on 64-bit kernel
 */
    typedef WPARAM                  KERNEL_WPARAM;
    typedef LPARAM                  KERNEL_LPARAM;
    typedef LRESULT                 KERNEL_LRESULT;

    #define KERNEL_WPARAM_TO_WPARAM(w)       (w)
    #define KERNEL_LPARAM_TO_LPARAM(l)       (l)
    #define KERNEL_LRESULT_TO_LRESULT(r)     (r)
    #define KERNEL_INT_PTR_TO_INT_PTR(i)     (i)
    #define KERNEL_ULONG_PTR_TO_ULONG_PTR(u) (u)
    #define KPBYTE_TO_PBYTE(p)               (p)
    #define KPRECT_TO_PRECT(p)               (p)
    #define KPSBDATA_TO_PSBDATA(p)           (p)
    #define KPVOID_TO_PVOID(p)               (p)
    #define KPWSTR_TO_PWSTR(p)               (p)
    #define KHANDLE_TO_HANDLE(h)             (h)
    #define KHBITMAP_TO_HBITMAP(h)           (h)
    #define KHBRUSH_TO_HBRUSH(h)             (h)
    #define KHFONT_TO_HFONT(h)               (h)
    #define KHICON_TO_HICON(h)               (h)
    #define KHIMC_TO_HIMC(h)                 (h)
    #define KHKL_TO_HKL(h)                   (h)
    #define KHRGN_TO_HRGN(h)                 (h)
    #define KHWND_TO_HWND(h)                 (h)
    typedef PROC KPROC;

    typedef PEB PEBSHARED, *PPEBSHARED;
    typedef TEB TEBSHARED, *PTEBSHARED;

    #define NtCurrentPebShared() NtCurrentPeb()
    #define NtCurrentTebShared() NtCurrentTeb()

    #define KERNEL_PAGE_SIZE PAGE_SIZE


DECLARE_KHANDLE(HCOLORSPACE);
DECLARE_KHANDLE(HDC);
DECLARE_KHANDLE(HFONT);
DECLARE_KHANDLE(HICON);
typedef KHICON KHCURSOR;    // HICON & HCURSOR are polymorphic
DECLARE_KHANDLE(HKL);
DECLARE_KHANDLE(HRGN);
DECLARE_KHANDLE(HWND);

typedef BYTE *              KPTR_MODIFIER   KPBYTE;
typedef WORD *              KPTR_MODIFIER   KPWORD;
typedef INT *               KPTR_MODIFIER   KPINT;
typedef DWORD *             KPTR_MODIFIER   KPDWORD;
typedef ULONG_PTR *         KPTR_MODIFIER   KPULONG_PTR;
typedef KERNEL_ULONG_PTR *  KPTR_MODIFIER   KPKERNEL_ULONG_PTR;
typedef WCHAR *             KPTR_MODIFIER   KLPWSTR;
typedef WCHAR *             KPTR_MODIFIER   KPWSTR;
typedef CHAR *              KPTR_MODIFIER   KLPSTR;
typedef CHAR *              KPTR_MODIFIER   KPSTR;


    #define KERNEL_MSG              MSG
    #define PKERNEL_MSG             PMSG

    #define COPY_KERNELMSG_TO_MSG(pmsg, pkmsg) RtlCopyMemory(pmsg, pkmsg, sizeof(MSG))
    #define COPY_MSG_TO_KERNELMSG(pkmsg, pmsg) RtlCopyMemory(pkmsg, pmsg, sizeof(MSG))


#endif // _W32WOW64_
