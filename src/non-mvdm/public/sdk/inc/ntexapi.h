
/*++ BUILD Version: 0008    // Increment this if a change has global effects

Copyright (c) Microsoft Corporation.  All rights reserved.

Module Name:

    ntexapi.h

Abstract:

    This module is the header file for the all the system services that
    are contained in the "ex" directory.

Author:

    David N. Cutler (davec) 5-May-1989

Revision History:

--*/

#ifndef _NTEXAPI_
#define _NTEXAPI_

#if _MSC_VER > 1000
#pragma once
#endif

#ifdef __cplusplus
extern "C" {
#endif


//
// Delay thread execution.
//


//
// Query and set system environment variables.
//

// begin_nthal

// end_nthal

//
// Boot entry management APIs.
//






// begin_ntifs begin_wdm begin_ntddk
//
// Event Specific Access Rights.
//


// end_ntifs end_wdm end_ntddk

//
// Event Information Classes.
//

typedef enum _EVENT_INFORMATION_CLASS {
    EventBasicInformation
    } EVENT_INFORMATION_CLASS;

//
// Event Information Structures.
//

typedef struct _EVENT_BASIC_INFORMATION {
    EVENT_TYPE EventType;
    LONG EventState;
} EVENT_BASIC_INFORMATION, *PEVENT_BASIC_INFORMATION;

//
// Event object function definitions.
//

NTSYSCALLAPI
NTSTATUS
NTAPI
NtCreateEvent (
    OUT PHANDLE EventHandle,
    IN ACCESS_MASK DesiredAccess,
    IN POBJECT_ATTRIBUTES ObjectAttributes OPTIONAL,
    IN EVENT_TYPE EventType,
    IN BOOLEAN InitialState
    );

NTSYSCALLAPI
NTSTATUS
NTAPI
NtQueryEvent (
    IN HANDLE EventHandle,
    IN EVENT_INFORMATION_CLASS EventInformationClass,
    OUT PVOID EventInformation,
    IN ULONG EventInformationLength,
    OUT PULONG ReturnLength OPTIONAL
    );

NTSYSCALLAPI
NTSTATUS
NTAPI
NtResetEvent (
    IN HANDLE EventHandle,
    OUT PLONG PreviousState OPTIONAL
    );

NTSYSCALLAPI
NTSTATUS
NTAPI
NtSetEvent (
    IN HANDLE EventHandle,
    OUT PLONG PreviousState OPTIONAL
    );


//
// Event Specific Access Rights.
//


//
// Event pair object function definitions.
//


//
// Mutant Specific Access Rights.
//

// begin_winnt

// end_winnt

//
// Mutant Information Classes.
//

//
// Mutant Information Structures.
//

//
// Mutant object function definitions.
//


// begin_ntifs begin_wdm begin_ntddk
//
// Semaphore Specific Access Rights.
//

// end_ntifs end_wdm end_ntddk

//
// Semaphore Information Classes.
//

//
// Semaphore Information Structures.
//

//
// Semaphore object function definitions.
//


// begin_winnt
//
// Timer Specific Access Rights.
//



// end_winnt
//
// Timer Information Classes.
//

//
// Timer Information Structures.
//

// begin_ntddk
//
// Timer APC routine definition.
//

// end_ntddk

//
// Timer object function definitions.
//


//
// System Time and Timer function definitions
//


//
//  Locally Unique Identifier (LUID) allocation
//


//
//  Universally Unique Identifier (UUID) time allocation
//


//
// Profile Object Definitions
//


//
// Performance Counter Definitions
//

NTSYSCALLAPI
NTSTATUS
NTAPI
NtQueryPerformanceCounter (
    OUT PLARGE_INTEGER PerformanceCounter,
    OUT PLARGE_INTEGER PerformanceFrequency OPTIONAL
    );


//
// Nt Api Profile Definitions
//

//
// Nt Api Profiling data structure
//



// begin_ntifs begin_ntddk

//
//  Driver Verifier Definitions
//

//
//  This structure is passed in by drivers that want to thunk callers of
//  their exports.
//

//
//  Driver Verifier flags.
//

// end_ntifs end_ntddk


//
// System Information Classes.
//

//
// System Information Structures.
//

// begin_winnt
// end_winnt

// begin_winnt

// end_winnt

#if DEVL

#if _MSC_VER >= 1200
#pragma warning(push)
#endif
#pragma warning(disable:4201)       // unnamed struct/union

#if _MSC_VER >= 1200
#pragma warning(pop)
#else
#pragma warning( default : 4201 )
#endif

#endif // DEVL

// begin_winnt

// end_winnt

NTSTATUS
NTAPI
NtQuerySystemInformation (
    IN SYSTEM_INFORMATION_CLASS SystemInformationClass,
    OUT PVOID SystemInformation,
    IN ULONG SystemInformationLength,
    OUT PULONG ReturnLength OPTIONAL
    );

//
// SysDbg APIs are available to user-mode processes via
// NtSystemDebugControl.
//


#define HARDERROR_PARAMETERS_FLAGSPOS   4
#define HARDERROR_FLAGS_DEFDESKTOPONLY  0x00020000

#define MAXIMUM_HARDERROR_PARAMETERS    5


#define DOSDEVICE_DRIVE_REMOVABLE   2
#define DOSDEVICE_DRIVE_FIXED       3
#define DOSDEVICE_DRIVE_CDROM       5
#define DOSDEVICE_DRIVE_RAMDISK     6

NTSYSCALLAPI
ULONG
NTAPI
NtGetTickCount(
    VOID
    );

NTSYSCALLAPI
NTSTATUS
NTAPI
NtQueryDefaultLocale(
    IN BOOLEAN UserProfile,
    OUT PLCID DefaultLocaleId
    );



//
// Global flags that can be set to control system behavior.
// Flag word is 32 bits.
//


//
// Routines for manipulating global atoms stored in kernel space
//


#ifdef __cplusplus
}
#endif

#endif // _NTEXAPI_
