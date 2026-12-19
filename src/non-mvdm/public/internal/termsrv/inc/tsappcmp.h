/*++

Copyright (c) 1998  Microsoft Corporation

Module Name:

    tsappcmp.h

Abstract:

    Terminal server application compatibility support

Author:

Revision History:

--*/

#ifndef _INC_TSAPPCMP
#define _INC_TSAPPCMP

// @@BEGIN_DDKSPLIT

//
// Compat flags for the register command, used for import table patching at run time.
// 
                                                            // load libs to go thru our redirected load lib first.
                                                            //
                                                            // The images marked as GLOBAL would still patch in the loadlibs
                                                            // regardless of this flag
                                                            
                                                   // the import-address-table
                                                   // So far, the following flags are defines/used:
                                                   //      TERMSRV_COMPAT_DONT_PATCH_IN_LOAD_LIBS
                                                   //

//
// Application compatibility flags
//
                                            // registry mapping.

                                            // execution completion, since some apps,
                                            // such as VS60WIX.EXE self spawn and 
                                            // parent dies immediately.

                                            // keyboard polling (WIN16 only)

//Registry extension flags

//
//  Clipboard compatibility flags
//

static __inline BOOLEAN IsTerminalServer(void)
{
    OSVERSIONINFOEXW version = { sizeof(version) };
    version.wSuiteMask = VER_SUITE_TERMINAL;
    return VerifyVersionInfoW(&version, VER_SUITENAME,
        VerSetConditionMask(0, VER_SUITENAME, VER_AND)) != FALSE;
}

//Kernel32 API's
typedef PWCHAR  (*PTERMSRVFORMATOBJECTNAME) (
                     IN LPCWSTR SrcObjectName
                    );
extern PTERMSRVFORMATOBJECTNAME gpTermsrvFormatObjectName;

typedef DWORD  (*PTERMSRVGETCOMPUTERNAME) (
                     OUT LPWSTR lpBuffer,
                     OUT LPDWORD nSize
                    );
extern PTERMSRVGETCOMPUTERNAME gpTermsrvGetComputerName;

typedef NTSTATUS (*PTERMSRVBUILDINIFILENAME)(
    OUT PUNICODE_STRING pFQName,
    IN PUNICODE_STRING pBaseFileName
    );

extern PTERMSRVBUILDINIFILENAME gpTermsrvBuildIniFileName;

typedef VOID (*PTERMSRVCORINIFILE)(
    PUNICODE_STRING pUserFullPath
    );

typedef BOOL (*PTERMSRVBUILDSYSINIPATH) (
    PUNICODE_STRING pIniPath,
    PUNICODE_STRING pSysPath,
    PUNICODE_STRING pUserPath
    );

extern PTERMSRVBUILDSYSINIPATH gpTermsrvBuildSysIniPath;

// @@END_DDKSPLIT

#ifdef __cplusplus
extern "C" {
#endif

WINBASEAPI
BOOL
WINAPI
SetTermsrvAppInstallMode( BOOL bState );
#ifdef __cplusplus
}
#endif

#endif

