/*++

Copyright (c) 1991  Microsoft Corporation

Module Name:

    XsProcs.h

Abstract:

    This header file contains procedure prototypes for XACTSRV.

Author:

    David Treadwell (davidtr) 05-Jan-1991
    Shanku Niyogi (w-shanku)

Revision History:

--*/

#ifndef _XSPROCS_
#define _XSPROCS_

//
// API handling routines.
//

NTSTATUS
XsNetServerGetInfo (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetServerSetInfo (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetMessageNameEnum (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetMessageNameGetInfo (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetMessageNameAdd (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetMessageNameDel (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetMessageBufferSend (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetServiceEnum (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetServiceInstall (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetServiceControl (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetWkstaGetInfo (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetWkstaSetInfo (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetUseEnum (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetUseAdd (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetUseDel (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetUseGetInfo (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetServiceGetInfo (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetServerEnum2 (
    API_HANDLER_PARAMETERS
    );

NTSTATUS
XsNetServerEnum3 (
    API_HANDLER_PARAMETERS
    );

#endif // ndef _XSPROCS_

