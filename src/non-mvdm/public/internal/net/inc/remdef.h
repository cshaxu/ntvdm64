/*++

Copyright (c) Microsoft Corporation. All rights reserved.

Module Name:

    RemDef.h

Abstract:

    Definition of descriptor strings for Net API remote calls.

Author:

    John Rogers (JohnRo)
    Shanku Niyogi (w-shanku)

--*/

#ifndef _REMDEF_
#define _REMDEF_

// These strings should NOT be passed over the network.
#define REM16_server_info_0             "QB16"
#define REM16_server_info_1             "QB16BBDz"
#define REM16_service_info_2            "B16WDWB64QQ"
#define REM16_use_info_0                "B9Bz"
#define REM16_use_info_1                "B9BzzWWWW"

//====================================================================
//
// SMB XACT message descriptors. These are the only descriptors that
// can be passed over the network, and must not have any internal-
// use-only characters as defined in RemTypes.h
//
//====================================================================

#define REMSmb_wksta_info_0              "WDzzzzBBDWDWWWWWWWWWWWWWWWWWWWzzW"
#define REMSmb_wksta_info_1              "WDzzzzBBDWDWWWWWWWWWWWWWWWWWWWzzWzzW"
#define REMSmb_wksta_info_10             "zzzBBzz"

#endif // ndef _REMDEF_
