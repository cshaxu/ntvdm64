/*++

Copyright (c) 1985 - 1999, Microsoft Corporation

Module Name:

    callproc.h

Abstract:

    Private DialogProc call routines
    Copied from ldrthunk.asm

Author:

    Joe Jones (joejo) 11-30-98

Revision History:

--*/

#ifndef _CALLPROC_
#define _CALLPROC_

#if defined(_X86_)

/*
 * Bug 246472 - joejo
 * fixup all DDE Callbacks since some apps make their callbacks
 * C-Style instead of PASCAL.
 */

#else

#endif

PWND FASTCALL ValidateHwnd(HWND hwnd);

#endif /* _CALLPROC_ */
