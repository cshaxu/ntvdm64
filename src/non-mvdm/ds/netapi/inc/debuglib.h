/*++

Copyright (c) 1990-1993 Microsoft Corporation

Module Name:

    DebugLib.h

Abstract:

    This include file defines the portable NetLib's debug stuff.

Author:

    John Rogers (JohnRo) 03-Apr-1991

Revision History:

    03-Apr-1991 JohnRo
        Created (copied stuff from LarryO's rdr/debug.h).
    13-Apr-1991 JohnRo
        Added debug flag for CONVSRV routine.
    16-Apr-1991 JohnRo
        Added NETLIB_DEBUG_ALL for use by RxTest.
    01-May-1991 JohnRo
        Added NETLIB_DEBUG_PACKSTR.
    02-May-1991 JohnRo
        Added NETLIB_DEBUG_PREFMAX.
    25-Jul-1991 JohnRo
        Quiet DLL stub debug output.  Delete unused DEBUG equate.
    26-Jul-1991 JohnRo
        Added NETLIB_DEBUG_SUPPORTS (this "API" is mostly used in DLL stubs).
    15-Aug-1991 JohnRo
        Implement downlevel NetWksta APIs.
    18-Oct-1991 JohnRo
        Implement remote NetSession APIs.
    30-Dec-1991 JohnRo
        Implemented NetLock helpers.
    06-May-1992 JohnRo
        Added NetpGetLocalDomainId() for PortUAS.
    10-May-1992 JohnRo
        Added debug prints to mem alloc code.
    10-May-1992 JohnRo
        Added debug output to translate service name routine.
    10-Jun-1992 JohnRo
        RAID 10324: net print vs. UNICODE.
        Added separate bit for RPC cache dumps.
    17-Aug-1992 JohnRo
        RAID 2920: Support UTC timezone in net code.
    09-Oct-1992 JohnRo
        Do full syntax checks in NetpIsUncComputerName etc.
        Help PC-LINT a little with different IF_DEBUG() macros.
    08-Feb-1993 JohnRo
        Made changes suggested by PC-LINT 5.0

--*/

#ifndef _DEBUGLIB_
#define _DEBUGLIB_

#include <windef.h>

// Debug trace level bits:

// NetpNtStatusToApiStatus:

// NetpRdrFsControlTree:

// NetpConvertServerInfo:

// NetpPackStr, NetpCopyStringToBuffer, NetpCopyDataToBuffer:

// NetpAdjustPreferedMaximum:

// RPC trace output (see also _RPCCACHE below)

// Security object helpers trace output

// Config file helpers trace output

// All net API DLL stubs (used by NetRpc.h):

// NetRemoteComputerSupports ("API" mostly used by DLL stubs):

// NetBIOS helpers trace output

// NetpConvertWkstaInfo:

// Netp routines in accessp.c

// NetpXxxxxStructureInfo:

// NetpXxxxxLock routines:

// NetpLogon routines:

// NetpGetLocalDomainId:

// NetpMemory{Allocate,Free,Reallocate}:

// NetpTranslateServiceName

// RPC cache dump output (see also _RPC above)

// Print structure char set conversion

// time_now and other time.c functions:

// NetpIsUncComputerNameValid etc:

/*lint -save -e767 */  // Don't complain about different definitions

#define IF_DEBUG(Function) \
    /*lint -save -e506 */  /* don't complain about constant values here */ \
    if (FALSE) \
    /*lint -restore */

/*lint -restore */  // Resume checking for different macro definitions

#endif // _DEBUGLIB_
