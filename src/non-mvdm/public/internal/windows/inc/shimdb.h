/*--

Copyright (c) Microsoft Corporation. All rights reserved.

Module Name:

    shimdb.h

Abstract:

    header for the database file access functions used by the App Compat shimming system

Author:

    dmunsil 02/02/2000

Revision History:

Notes:

    This "database" is more of a tagged file, designed to mimic the structure of an XML
    file. An XML file can be converted into this packed data format easily, and all strings
    will by default be packed into a stringtable and referenced by a DWORD identifier, so files
    that contain a lot of common strings (like the XML used by the App Compat tema) will not
    bloat.

    To see the actual tags used by the shimdb, look in shimtags.h.

    For the high-level interface used by the loader in NTDLL, look at ntbaseapi.c

--*/

#ifndef _SHIMDB_H_
#define _SHIMDB_H_

/*++

    Supported configurations:

        UNICODE with NT apis
        ANSI    with WIN32 apis

    By default the library is UNICODE
    To use (and link) Win32 library

--*/

#ifdef SDB_ANSI_LIB

    #define LPCTSTR LPCSTR
    #define LPTSTR  LPSTR
    #define TCHAR   CHAR

#else

    #define LPCTSTR LPCWSTR
    #define LPTSTR  LPWSTR
    #define TCHAR   WCHAR

#endif

#define SDBAPI          STDAPICALLTYPE

typedef WORD            TAG;

typedef DWORD           TAGID;

//
// define TAGREF so we can use tags accross databases
//
typedef DWORD           TAGREF;

///////////////////////////////////////////////////////////////////////////////
//
// TAG TYPES
//

//
// The most significant 4 bits tell you the basic type and size of data,
// and the lower 12 are the specific tag.
//
// In this way, even if we add more tags to the db, older readers can read
// the data because the type is either implied (for the first 5 types)
// or supplied (for all other types).
//
// WARNING: it is important that only the first 5 types have implied sizes.
// any future types should use a size or backwards compatibility will not be
// maintained.

//
// The following tags have an implied size.
//

//
// These tags have a size after them (the size is type TAG_OFFSET)
//

//
// Special define for stripping out just the type from a tag.
//

//
// This macro strips off the lower bits of the TAG and returns the upper bits, which
// give the basic type of tag. All the tag types are defined above.
//
// The type info is purely used internally by the DB to tell whether the tag has
// an implied size, or if the DB needs to do something special with the data before
// handing it back to the caller.
//

typedef PVOID HSDB;

struct tagHOOKAPI;

typedef struct tagHOOKAPIEX {
    DWORD               dwShimID;
    struct tagHOOKAPI*  pTopOfChain;
    struct tagHOOKAPI*  pNext;

} HOOKAPIEX, *PHOOKAPIEX;

typedef struct tagHOOKAPI {

    char*   pszModule;                  // the name of the module
    char*   pszFunctionName;            // the name of the API in the module
    PVOID   pfnNew;                     // pointer to the new stub API
    PVOID   pfnOld;                     // pointer to the old API
    DWORD   dwFlags;                    // used internally - important info about status
    union {
        struct tagHOOKAPI* pNextHook;   // used internally - (obsolete -- old mechanism)
        PHOOKAPIEX pHookEx;             // used internally - pointer to an internal extended
                                        //                   info struct
    };
} HOOKAPI, *PHOOKAPI;

//
// OBSOLETE !
//
// If the hook DLL ever patches LoadLibraryA/W it must call PatchNewModules
// so that the shim knows to patch any new loaded DLLs
//

//
// These structures are part of the protocol between NTVDM and the shim engine
// for patching task "import tables"
//

//
// Shim engine notification events
//

//
// This is the prototype for the notification function
// that the shim engine calls into the shim DLLs for various
// reasons (defined above).
//

///////////////////////////////////////////////////////////////////////////////
//
// PATCH STRUCTURES
//

typedef struct _PATCHOP {

    DWORD   dwOpcode;               // Opcode to be performed
    DWORD   dwNextOpcode;           // Relative offset to next opcode
    #pragma warning( disable : 4200 )
    BYTE    data[];                 // Data for this operation type is dependent
                                    // on the op-code.
    #pragma warning( default : 4200 )

} PATCHOP, *PPATCHOP;

typedef struct _RELATIVE_MODULE_ADDRESS {

    DWORD address;           // Relative address from beginning of loaded module
    BYTE  reserved[3];       // Reserved for system use
    WCHAR moduleName[32];    // Module name for this address.

} RELATIVE_MODULE_ADDRESS, *PRELATIVE_MODULE_ADDRESS;

typedef struct _PATCHWRITEDATA {

    DWORD                   dwSizeData;     // Size of patch data in bytes
    RELATIVE_MODULE_ADDRESS rva;            // Relative address where this patch data is
                                            // to be applied.
    #pragma warning( disable : 4200 )
    BYTE                    data[];         // Patch data bytes.
    #pragma warning( default : 4200 )

} PATCHWRITEDATA, *PPATCHWRITEDATA;

typedef struct _PATCHMATCHDATA {

    DWORD                   dwSizeData;     // Size of matching data data in bytes
    RELATIVE_MODULE_ADDRESS rva;            // Relative address where this patch data is
                                            // to be verified.
    #pragma warning( disable : 4200 )
    BYTE                    data[];         // Matching data bytes.
    #pragma warning( default : 4200 )

} PATCHMATCHDATA, *PPATCHMATCHDATA;

typedef enum _PATCHOPCODES {
   
    PEND = 0, // no more opcodes
    PSAA,     // Set Activate Address, SETACTIVATEADDRESS
    PWD,      // Patch Write Data, PATCHWRITEDATA
    PNOP,     // No Operation
    PMAT,     // Patch match the matching bytes but do not replace the bytes.

} PATCHOPCODES;

//
// HEADER STRUCTURE
//
                                            // change (like TAG size, etc.)

//
// INDEX_RECORD STRUCTURE
//

#pragma pack (push, 4)

#pragma pack (pop)

//
// Forward declaration.
//
struct _DB;
typedef struct _DB* PDB;

//
// This flag is used in apphelp entries.
// When set, it denotes entries that only have apphelp information.
//

typedef enum _PATH_TYPE {
    DOS_PATH,
    NT_PATH
} PATH_TYPE;

#define SDB_MAX_LAYERS  8
#define SDB_MAX_EXES    4
#define SDB_MAX_SDBS    16

typedef struct tagSDBQUERYRESULT {
    
    TAGREF atrExes[SDB_MAX_EXES];
    TAGREF atrLayers[SDB_MAX_LAYERS];
    TAGREF trAppHelp;                   // If there is an apphelp to display, the EXE
                                        // entry will be here.

    DWORD  dwExeCount;                  // number of elements in atrexes
    DWORD  dwLayerCount;                // number of elements in atrLayers

    GUID   guidID;                      // last exe's GUID
    DWORD  dwFlags;                     // last exe's flags

    //
    // New entries are here to preserve compatibility.
    // Only some entries will be valid in this map.
    //
    DWORD  dwCustomSDBMap;              // entry map, technically not needed
    GUID   rgGuidDB[SDB_MAX_SDBS];

} SDBQUERYRESULT, *PSDBQUERYRESULT;

//
// Information related to TAG_DRIVER tag in the db.
// Use SdbReadDriverInformation to retrieve this struct.
//

//
// Flags used by SDBDATABASEINFO.dwFlags
//

typedef struct tagSDBDATABASEINFO {
    
    DWORD    dwFlags;         // flags -- which struct members are valid (and
                              // perhaps flags relevant to db content in the future
    DWORD    dwVersionMajor;  // major version
    DWORD    dwVersionMinor;  // minor version (time stamp)
    LPTSTR   pszDescription;  // description, optional
    GUID     guidDB;          // database id

} SDBDATABASEINFO, *PSDBDATABASEINFO;

///////////////////////////////////////////////////////////////////////////////
//
// APIs to read/write/access the shim database
//

//
// READ functions
//

//
// GENERAL ACCESS FUNCTIONS
//

//////////////////////////////////////////////////////////////////////////
// Grab Matching Information Function Declaration
//

//
// Filters available for SdbGrabMatchingInfo
//

//
// Module-type constants
//

//////////////////////////////////////////////////////////////////////////
//
// TAGREF functions
//
//////////////////////////////////////////////////////////////////////////

//
// SEARCH functions
//

//
// DB access APIs
//

//
// Flags for SdbInitDatabase.
//

                                                // database type-related bits
//
// The flags could be OR'd with SDB_DATABASE_* bits
//

HSDB
SDBAPI
SdbInitDatabase(
    IN DWORD dwFlags,
    IN LPCTSTR pszDatabasePath
    );

VOID
SDBAPI
SdbReleaseDatabase(
    IN HSDB hSDB
    );

//
// Information - retrieval functions
//

BOOL
SDBAPI
SdbGetDatabaseInformationByName(
    IN LPCTSTR pszDatabase,
    OUT PSDBDATABASEINFO* ppdbInfo
    );

//
// The function below exists only in user mode on win32 platform
//
BOOL
SDBAPI
SdbUnregisterDatabase(
    IN GUID* pguidDB
    );

BOOL
SDBAPI
SdbGetDatabaseRegPath(
    IN  GUID*  pguidDB,
    OUT LPTSTR pszDatabasePath,
    IN  DWORD  dwBufferSize      // size (in tchars) of the buffer
    );

/////////////////////////////////////////////////////////////////

//
// Database types
// for SdbResolveDatabase and SdbRegisterDatabase
//

//
// flag that indicates that the database is the default one
// WILL NOT be set for custom databases
//

//
// types - one or more apply depending on the contents of the database
// (see HID_DATABASE_TYPE values, they should match database types 1:1)

//
// These constants should be used when derefencing "main" databases
//

//
// These are internal GUIDs that always reference certain global databases
//
//
// the following GUIDs are actually declared in sdbapi.c
//
EXTERN_C const GUID FAR GUID_SYSMAIN_SDB;
EXTERN_C const GUID FAR GUID_APPHELP_SDB;
EXTERN_C const GUID FAR GUID_APPHELP_SP_SDB;
EXTERN_C const GUID FAR GUID_SYSTEST_SDB;
EXTERN_C const GUID FAR GUID_DRVMAIN_SDB;
EXTERN_C const GUID FAR GUID_MSIMAIN_SDB;

BOOL
SDBAPI
SdbRegisterDatabase(
    IN LPCTSTR pszDatabasePath,
    IN DWORD   dwDatabaseType
    );

DWORD
SDBAPI
SdbResolveDatabase(
    IN  GUID*   pguidDB,            // pointer to the database guid to resolve
    OUT LPDWORD lpdwDatabaseType,   // optional pointer to the database type
    OUT LPTSTR  pszDatabasePath,    // optional pointer to the database path
    IN  DWORD   dwBufferSize        // size of the buffer pszDatabasePath in tchars
    );

//
// GUID manipulation apis - not platform dependent
//

//
// open/create and close database.
//

PDB
SDBAPI
SdbOpenDatabase(
    IN  LPCTSTR   pwszPath,
    IN  PATH_TYPE eType
    );

BOOL
SDBAPI
SdbOpenLocalDatabase(
    IN  HSDB    hSDB,
    IN  LPCTSTR pwszLocalDatabase
    );

BOOL
SDBAPI
SdbCloseLocalDatabase(
    IN  HSDB    hSDB
    );

PDB
SDBAPI
SdbCreateDatabase(
    IN  LPCWSTR   pwszPath,
    IN  PATH_TYPE eType
    );

void
SDBAPI
SdbCloseDatabase(
    IN  PDB pdb
    );

//
// Search the database looking for an entry for the specified exe.
//

//
// Flags for SdbGetMatchingExe dwFlags
//

TAGREF
SdbGetLayerTagReg(
    IN  HSDB    hSDB,
    IN  LPCTSTR szLayer
    );

LPTSTR
SDBAPI
SdbGetLayerName(
    IN  HSDB   hSDB,
    IN  TAGREF trLayer
    );

//
// MSI-specific functionality
//

//
// Information for any individual MSI package
//

//
// "disable" registry entry masks
//

//
// Flags used by Get/SetPermLayerKeys
//

//
// APIs to pack/unpack appcompat data package.
//

//
// DLL functions
//

BOOL
SdbGetDllPath(
    IN  HSDB   hSDB,
    IN  TAGREF trDllRef,
    OUT LPTSTR pwszBuffer
    );

//
// PATCH functions
//

//
// SDBDRIVERINFO query function
//

//
// Defines to keep kernel-mode code more readable
//

//
// Query attribute APIs
//

//
// Get item from item ref
//

// INDEX functions

//
// These macros allow to make a key from dword or a guid
//

#if defined(_WIN64)

#else /* ! WIN64 */

#endif /* WIN64 */

//
// WRITE FUNCTIONS
//

////////////////////////////////////////////////////////////////////////////////////////////
//
//  Attribute retrieval
//
//

//
//  Attribute Information
//  identified by a tag
//
//

//
// Flags that go into ATTRINFO's dwFlags field
//
//

                                        // and failed

////////////////////////////////////////////////////////////////////////////////////////////
//
//
// High-level functions to extract information related to apphelp
//
//

////////////////////////////////////////////////////////////////////////////////////////////
//
//
// A few functions from apphelp.dll
//
//

typedef struct _NTVDM_FLAGS {
    
    DWORD   dwWOWCompatFlags;
    DWORD   dwWOWCompatFlagsEx;
    DWORD   dwUserWOWCompatFlags;
    DWORD   dwWOWCompatFlags2;
    DWORD   dwWOWCompatFlagsFE;
    DWORD   dwFlagsInfoSize;        // size of the memory area pointed to by pFlagsInfo
    PVOID   pFlagsInfo;             // pointer that is used to store flags-related information

} NTVDM_FLAGS, *PNTVDM_FLAGS;

//
// Macros we use to obtain flags command lines
//

typedef struct _APPHELP_INFO {

    //
    //  html help id mode
    //
    DWORD   dwHtmlHelpID;       // html help id
    DWORD   dwSeverity;         // must have
    LPCTSTR lpszAppName;
    GUID    guidID;             // entry guid

    //
    //  Conventional mode
    //
    TAGID   tiExe;              // the TAGID of the exe entry within the DB
    GUID    guidDB;             // the guid of the DB that has the EXE entry

    BOOL    bOfflineContent;
    BOOL    bUseHTMLHelp;
    LPCTSTR lpszChmFile;
    LPCTSTR lpszDetailsFile;
    
    //
    // preserve users choice on the dialog if user chooses to persist settings
    //
    BOOL    bPreserveChoice;
    BOOL    bMSI;

} APPHELP_INFO, *PAPPHELP_INFO;

////////////////////////////////////////////////////////////////////////////////////////////
//
//
// Functions to access apphelp functionality
//
//

BOOL
ApphelpGetNTVDMInfo(
    IN  LPCWSTR pwszPath,       // path to the app in NT format
    IN  LPCWSTR pwszModule,     // module name
    IN  LPCWSTR pEnvironment,   // pointer to the environment of the task that is
                                // being created or NULL if we are to use the main NTVDM
                                // environment block.
    OUT LPWSTR pszCompatLayer,  // The new compat layer variable. with format:
                                // "Alpha Bravo Charlie" -- allow 256 chars for this.
    OUT PNTVDM_FLAGS pFlags,    // The flags
    OUT PAPPHELP_INFO pAHInfo,
    OUT HSDB *phDatabase,
    OUT PSDBQUERYRESULT pQueryResult
    );

BOOL
ApphelpShowDialog(
    IN  PAPPHELP_INFO   pAHInfo,    // the info necessary to find the apphelp data
    IN  PHANDLE         phProcess   // [optional] returns the process handle of
                                    // the process displaying the apphelp.
                                    // When the process completes, the return value
                                    // (from GetExitCodeProcess()) will be zero
                                    // if the app should not run, or non-zero
                                    // if it should run.
    );

typedef enum tagAPPHELPINFORMATIONCLASS {
    ApphelpFlags,
    ApphelpExeName,
    ApphelpAppName,
    ApphelpVendorName,
    ApphelpHtmlHelpID,
    ApphelpProblemSeverity,
    ApphelpLinkURL,
    ApphelpLinkText,
    ApphelpTitle,
    ApphelpDetails,
    ApphelpContact,
    ApphelpHelpCenterURL,
    ApphelpExeTagID,
    ApphelpDatabaseGUID  // this is guid of a database containing the match
} APPHELPINFORMATIONCLASS;

PDB
SDBAPI
SdbOpenApphelpDetailsDatabase(
    IN LPCWSTR pwsDetailsDatabasePath OPTIONAL
    );

//
// WOW cmd line for flags interface
// instead of calling SdbQueryFlagInfo the macros above should be used
//

////////////////////////////////////////////////////////////////////////////////////////////
//
//  App Verifier macros/defs
//
//

//
// FLAGS for verifier shims (all flags default to FALSE)
//

#define AVRF_FLAG_NO_DEFAULT    0x00000001      // this shim should not be turned on by default
                                                // be applied to an app
                                                // a page to the options dialog

//
// GROUPS for verifier shims (by default, shims are in no groups)
//

//
// magic number tells us if we're using the same shim interface
//
#define VERIFIER_SHIMS_MAGIC  'avfr'

//
// special callback, so a shim can be notified when it is activated or deactivated for a
// specific application.
//

//
// Where we store default verifier shim settings
//
#define AVRF_DEFAULT_SETTINGS_NAME_A  "{default}"

#define ENUM_SHIMS_MAGIC  'enum'

////////////////////////////////////////////////////////////////////////////////////////////
//
//  Miscelaneous macros/defs
//
//

//
// Match modes for EXEs
//
#define MATCH_NORMAL    0
#define MATCH_EXCLUSIVE 1
#define MATCH_ADDITIVE  2

//
// the struct below packs into a WORD
// older compilers won't like this union
// (because of nameless members)
//

typedef union tagMATCHMODE {
    struct {
        USHORT Type : 4; // type of match
        USHORT Flags: 4; // flags for matching

        // future expansion here

    };

    WORD  wMatchMode;         // we use this to init from the database

    DWORD dwMatchMode;        // this is the "whole" match mode

} MATCHMODE, *PMATCHMODE;

//
// match modes:
//
// normal    -- find a match, we're done
// additive  -- keep the match, then keep matching according to flags
// exclusive -- keep the match, throw away all other matches
//

static const MATCHMODE MatchModeDefaultMain   = { { MATCH_NORMAL,   0 } };

static const MATCHMODE MatchModeDefaultCustom = { { MATCH_ADDITIVE, 0 } };

//
// Pre-defined match modes for shimdbc
//

static const MATCHMODE MatchModeNormal    = { { MATCH_NORMAL,    0   } };
static const MATCHMODE MatchModeAdditive  = { { MATCH_ADDITIVE,  0   } };
static const MATCHMODE MatchModeExclusive = { { MATCH_EXCLUSIVE, 0   } };

//
// Runtime platform flags
//

//
// Shimdbc compile-time platform (OS_PLATFORM) flags
//

//
// These definitions are used for OS SKU attribute tags on EXE entries
//

#ifndef ARRAYSIZE
#define ARRAYSIZE(rg) (sizeof(rg)/sizeof((rg)[0]))
#endif

#ifndef OFFSETOF
#define OFFSETOF offsetof
#endif

//
// our reg key locations
//

// NT API versions

//
// our reg key locations
//

#define POLICY_VALUE_APPHELP_LOG_A      "LogAppHelpEvents"

//
// our reg key locations
//

//
// LUA all-users redirection location
//

//
// debug output support
//

//
// This flag marks the debug out for pipe
//

#define DBGPRINT(_x_)

///////////////////////////////////////////////////////////////////////////////
//
// SHIM TAGS
//

//
// Function to get the tag names given a tag ID.
//
// WARNING !!! : If you add new tags make sure you update SdbApi\attributes.c
//               with the name of the tag in the global gaTagInfo.
//

//
// LIST types for shimdb
//

//
// STRINGREF types for shimdb
//

//
// DWORD types for shimdb
//

//
// STRING types
//

//
// NULL types for shimdb (existence/nonexistence is treated like a BOOL)
//

//
// QWORD types for shimdb
//

//
// BINARY types for shimdb
//

//
// INDEX types for shimdb
//

//
// WORD types
//

//
// let the typedefs take the course..
//

#undef LPCTSTR
#undef LPTSTR
#undef TCHAR

#endif // _SHIMDB_H_

