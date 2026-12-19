/*++ BUILD Version: 0001    // Increment this if a change has global effects

Copyright (c) Microsoft Corporation.  All rights reserved.

Module Name:

    ntpnpapi.h

Abstract:

    This module contains the user APIs for NT Plug and Play, along
    with any public data structures needed to call these APIs.

    This module should be included by including "nt.h".

Author:

    Lonny McMichael (lonnym) 02/06/1995

Revision History:

--*/

#ifndef _NTPNPAPI_
#define _NTPNPAPI_

#if _MSC_VER > 1000
#pragma once
#endif

#include <cfg.h>

#ifdef __cplusplus
extern "C" {
#endif

//
// Define the NtPlugPlayControl Classes
//

//
//Define the Target Structure for PNP Notifications
//

//
// Define the custom notification for the u-mode
// receipient of ReportTargetDeviceChange.
// The following structure header is used for all other (i.e., 3rd-party)
// target device change events.  The structure accommodates both a
// variable-length binary data buffer, and a variable-length unicode text
// buffer.  The header must indicate where the text buffer begins, so that
// the data can be delivered in the appropriate format (ANSI or Unicode)
// to user-mode recipients (i.e., that have registered for handle-based
// notification via RegisterDeviceNotification).
//

//
// Define an Asynchronous Procedure Call for PnP event notification
//

//
// Define the NtPlugPlayControl Classes
//

//
// Define a device control structure for
//     PlugPlayControlEnumerateDevice
//     PlugPlayControlRegisterNewDevice
//     PlugPlayControlDeregisterDevice
//     PlugPlayControlInitializeDevice
//     PlugPlayControlStartDevice
//     PlugPlayControlUnlockDevice
//     PlugPlayControlRetrieveDock
//     PlugPlayControlResetDevice
//     PlugPlayControlHaltDevice
//

//
// Control flags for PlugPlayControlEnumerateDevice
//

//
// Control flags for PlugPlayControlHaltDevice
//

//
// Define control structure for
//     PlugPlayControlQueryAndRemoveDevice
//

//
// Values for Flags in PLUGPLAY_CONTROL_QUERY_AND_REMOVE_DATA
//

//
// Define control structure for
//     PlugPlayControlUserResponse
//

//
// Define control structure for
//     PlugPlayControlGenerateLegacyDevice
//

//
// Define control structure for
//     PlugPlayControlGetInterfaceDeviceList
//

//
// Define control structure for
//     PlugPlayControlProperty
//

//
// Values for PropertyType in PLUGPLAY_CONTROL_PROPERTY_DATA
//
#define PNP_PROPERTY_REMOVAL_POLICY_HARDWARE_DEFAULT    0x0000000A

//
// Define control structure for
//     PlugPlayControlDeviceClassAssociation
//

//
// Define control structure for
//     PlugPlayControlGetRelatedDevice
//

//
// Values for Relation in PLUGPLAY_CONTROL_RELATED_DEVICE_DATA
//

//
// Define control structure for
//     PlugPlayControlGetInterfaceDeviceAlias
//

//
// Define control structure for
//     PlugPlayControlGetDeviceStatus
//

//
// Values for Operation in PLUGPLAY_CONTROL_STATUS_DATA
//

//
// Define control structure for
//     PlugPlayControlGetDeviceDepth
//

//
// Define control structure for
//     PlugPlayControlQueryDeviceRelations
//

//
// Define control structure for
//     PlugPlayControlTargetDeviceRelation
//

//
// Define control structure for
//     PlugPlayControlQueryInstallList
//

//
// Define control structure for
//     PlugPlayControlRetrieveDock
//

//
// Structures used by conflict detection
// PlugPlayControlQueryConflictList
//
// PLUGPLAY_CONTROL_CONFLICT_LIST
// is a header, followed by array of PLUGPLAY_CONTROL_CONFLICT_ENTRY,
// followed immediately by PLUGPLAY_CONTROL_CONFLICT_STRINGS
// DeviceType is translated between UserMode and KernelMode
//

//
// Define control structure for
//      PlugPlayControlGetBlockedDriverList
//

//
// Plug and Play user APIs
//

#ifdef __cplusplus
}
#endif

#endif // _NTPNPAPI_
