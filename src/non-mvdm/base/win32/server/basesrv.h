/*++

Copyright (c) 1990  Microsoft Corporation

Module Name:

    basesrv.h

Abstract:

    This is the main include file for the Windows 32-bit Base API Server
    DLL.

Author:

    Steve Wood (stevewo) 10-Oct-1990

Revision History:

--*/

//
// Include Common Definitions.
//

#include "nt.h"
#include "ntrtl.h"
#include "nturtl.h"
#include <base.h>

//
// Include server definitions for CSR
//

#include "ntcsrsrv.h"
#include "compat/include/base_server_native.h"

//
// Include message definitions for communicating between client and server
// portions of the Base portion of the Windows subsystem
//

#include "basemsg.h"

#include "SxsApi.h"

//
//  
//  WX86 needs to be enabled on the server side, since it
//  may be enabled in a 32bit dll such as kernel32.dll
//  that reads from the csrss shared memory.

#if defined(_AXP64_) && !defined(WX86)
#define WX86 1
#endif

//
// Routines and data defined in srvinit.c
//

UNICODE_STRING BaseSrvWindowsDirectory;
UNICODE_STRING BaseSrvWindowsSystemDirectory;
#if defined(WX86)
UNICODE_STRING BaseSrvWindowsSys32x86Directory;
#endif
PBASE_STATIC_SERVER_DATA BaseSrvpStaticServerData;

VOID
BaseClientDisconnectRoutine(
    IN PCSR_PROCESS Process
    );

//
// Routines defined in srvbeep.c
//

//
// Routines defined in srvtask.c
//

typedef BOOL (*PFNNOTIFYPROCESSCREATE)(DWORD,DWORD,DWORD,DWORD);
extern PFNNOTIFYPROCESSCREATE UserNotifyProcessCreate;

WORD BaseSrvGetTempFileUnique;

ULONG
BaseSrvCreateProcess(
    IN OUT PCSR_API_MSG m,
    IN OUT PCSR_REPLY_STATUS ReplyStatus
    );

//
// Routines defined in srvnls.c
//

//
// Routines defined in srvini.c
//

//
// Terminal Server specific defines
//

//
// Routines defined in srvaccess.c
//

//
//  Routines defined in srvsxs.c
//

union _BASE_SRV_SXS_STREAM_UNION_WITH_VTABLE;

NTSTATUS
BaseSrvSxsGetActivationContextGenerationFunction(
    OUT PSXS_GENERATE_ACTIVATION_CONTEXT_FUNCTION* Function,
    OUT PDWORD_PTR Cookie
    );

NTSTATUS
BaseSrvSxsReleaseActivationContextGenerationFunction(
    IN DWORD_PTR Cookie
    );

struct _BASE_SRV_SXS_SYSTEM_DEFAULT_ACTIVATION_CONTEXT;

typedef struct _BASE_SRV_SXS_SYSTEM_DEFAULT_ACTIVATION_CONTEXT {
    HANDLE               Section;
    const UNICODE_STRING ProcessorArchitectureString;
    const ULONG          ProcessorArchitecture;
} BASE_SRV_SXS_SYSTEM_DEFAULT_ACTIVATION_CONTEXT, *PBASE_SRV_SXS_SYSTEM_DEFAULT_ACTIVATION_CONTEXT;

// validates pointers

// assumes pointers are valid

PVOID BaseSrvSharedHeap;
ULONG BaseSrvSharedTag;

PVOID BaseSrvHeap;
ULONG BaseSrvTag;

#define MAKE_TAG( t ) (RTL_HEAP_MAKE_TAG( BaseSrvTag, t ))

#define VDM_TAG 1

#include <vdmapi.h>
#include "srvvdm.h"
#include "basevdm.h"
#include <stdio.h>
#include "winnlsp.h"

extern PGET_NLS_SECTION_NAME pGetNlsSectionName;

extern UNICODE_STRING BaseSrvSxsDllPath;

