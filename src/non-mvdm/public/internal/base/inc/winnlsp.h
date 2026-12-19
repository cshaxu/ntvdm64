
/*++ BUILD Version: 0003    // Increment this if a change has global effects

Copyright (c) Microsoft Corporation.  All rights reserved.

Module Name:

    winnlsp.h

Abstract:

    Private procedure declarations, constant definitions, and macros for the
    NLS component.

--*/

#ifndef _WINNLSP_
#define _WINNLSP_

#ifdef __cplusplus
extern "C" {
#endif

//
//  Flags for DLL Code Page Translation Function.
//

#define LCMAP_IGNOREDBCS          0x80000000  // don't casemap DBCS characters

//
// LCType to represent the registry locale value
//
WINBASEAPI
BOOL
WINAPI
InvalidateNLSCache(void);

//
//  This private API is only called by the Complex Script
//  Language Pack (CSLPK).
//

//
// This API is called only from intl.cpl when the user
// locale changes.
//

//
// This API is called by system console Apps
//

//
// This API can be used to verify if a UI language is installed.
//
//
// These definitions are used by both winnls and base\server
//

//
//  Names of Registry Value Entries.
//
#define NLS_VALUE_DEFAULT          L"Default"

//  User Info

//
//  String constants for CreateSection/OpenSection name string.
//
#define NLS_SECTION_CPPREFIX       L"\\NLS\\NlsSectionCP"
#define NLS_SECTION_LANGPREFIX     L"\\NLS\\NlsSectionLANG"

//
//  Unicode file names.
//  These files will always be installed by setup in the system directory,
//  so there is no need to put these names in the registry.
//

//
//  Default file names if registry is corrupt.
//

//
//  Default section names if registry is corrupt.
//

#ifdef _WINDOWS_BASE
//
//  winnls routines that are called from base\server.  The prototypes must
//  continue to match the typedefs.
//

typedef ULONG
(*PGET_NLS_SECTION_NAME)(
    UINT Value,
    UINT Base,
    UINT Padding,
    LPWSTR pwszPrefix,
    LPWSTR pwszSecName,
    UINT cchSecName);
ULONG
GetNlsSectionName(
    UINT Value,
    UINT Base,
    UINT Padding,
    LPWSTR pwszPrefix,
    LPWSTR pwszSecName,
    UINT cchSecName);

WINBASEAPI BOOL WINAPI
IsValidCodePage(
    UINT CodePage);

#endif // _WINDOWS_BASE

#ifdef __cplusplus
}
#endif

#endif // _WINNLSP_
