/*++

Copyright (c) 1991-1992 Microsoft Corporation

Module Name:

    XsUnicod.c

Abstract:

    This module contains Unicode routines for XACTSRV.

Author:

    Shanku Niyogi (w-shankn)   27-Sep-1990

Revision History:

--*/

#include "xactsrvp.h"



LPWSTR
XsDupStrToWStr(
    IN LPSTR Src
    )

/*++

Routine Description:

    This routine is an ANSI->Unicode equivalent of the run-time strdup
    function.

Arguments:

    Src - A pointer to the source string.

Return Value:

    LPWSTR - Pointer to the destination string if successful, NULL otherwise.
        Memory must be freed with LocalFree.

--*/

{

    int length = (int)strlen( Src ) + 1;
    LPWSTR dest = LocalAlloc( LMEM_FIXED, sizeof(WCHAR) * length );
    if (dest && !MultiByteToWideChar(CP_OEMCP, 0, Src, -1, dest, length)) {
        LocalFree( dest );
        return NULL;
    }
    return dest;

} // XsDupStrToWStr
