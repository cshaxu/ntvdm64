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
#include <prefix.h>     // PREFIX_ equates.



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
        Memory must be freed with NetpMemoryFree.

--*/

{

    LPWSTR dest = NULL;

    if (( dest = NetpMemoryAllocate(sizeof(WCHAR) * ( strlen( Src ) + 1 )))
           == NULL ) {

        return NULL;

    }

    NetpCopyStrToWStr( dest, Src );
    return dest;

} // XsDupStrToWStr




VOID
XsCopyBufToTBuf(
    OUT LPBYTE Dest,
    IN LPBYTE Src,
    IN DWORD SrcSize
    )

/*++

Routine Description:

    This routine is a ANSI->Unicode equivalent of the run-time memcpy
    function.

Arguments:

    Dest - A pointer to the destination buffer.

    Src - A pointer to the source buffer.

    SrcSize - The size, in bytes, of the source buffer.

Return Value:

    none.

--*/

{
    DWORD finalDestSize;
    DWORD destSize = SrcSize * sizeof(WCHAR);   // max byte count for dest.
    NTSTATUS ntStatus;

    if ( (Dest == NULL) || (Src == NULL) || (SrcSize == 0) ) {

        return;
    }
    NetpAssert( destSize > 0 );

    ntStatus = RtlOemToUnicodeN(
            (PWSTR) Dest,               // UNICODE string
            (ULONG) destSize,           // max bytes in UNICODE buffer
            (PULONG) & finalDestSize,   // final bytes in UNICODE buffer
            (PCHAR) Src,                // OEM string
            (ULONG) SrcSize             // bytes in OEM string
            );

    if ( !NT_SUCCESS( ntStatus ) ) {
        IF_DEBUG(ERRORS) {
            NetpKdPrint(( PREFIX_XACTSRV
                "XsCopyBufToTBuf: unexpected return code from "
                "RtlOemToUnicodeN: " FORMAT_NTSTATUS ".\n",
                ntStatus ));
        }
    }

} // XsCopyBufToTBuf
