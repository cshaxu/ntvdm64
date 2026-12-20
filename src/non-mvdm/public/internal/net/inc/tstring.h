/*++

Copyright (c) Microsoft Corporation. All rights reserved.

Module Name:

    tstring.h

Abstract:

    This include file contains manifests and macros to be used to integrate
    the TCHAR and LPTSTR definitions

    Note that our naming convention is that a "size" indicates a number of
    bytes whereas a "length" indicates a number of characters.

Author:

    Richard Firth (rfirth) 02-Apr-1991

--*/

#ifndef _TSTRING_H_INCLUDED
#define _TSTRING_H_INCLUDED

#include <lmcons.h>     // NET_API_STATUS.
#include <tstr.h>       // tstring stuff, used in macros below.

//
// Eventually, most uses of non-UNICODE strings should refer to the default
// codepage for the LAN.  The NetpCopy functions support the default codepage.
// The other STR macros may not.
//
VOID
NetpCopyWStrToStr(
    OUT LPSTR  Dest,            // string in default LAN codepage
    IN  LPWSTR Src
    );

#endif  // _TSTRING_H_INCLUDED
