#ifndef WOW_OLE_DESCRIPTOR_PRIVATE_H
#define WOW_OLE_DESCRIPTOR_PRIVATE_H
/* OPENNT-HOST-297: finite C declaration facade; original thop.hxx private
 * records and SDK oleidl.h OBJECTDESCRIPTOR retain their complete fields. */
#include <windows.h>
#include <oleidl.h>
/* OLE uses the public WOW32 ABI, not WOW32 private implementation headers.
 * Pointer/handle widths match OpenNT wow.h; API declarations below match
 * public/sdk/inc/wownt32.h. Conversion directions match thoputil.cxx. */
typedef WORD HMEM16;
typedef DWORD VPVOID;
typedef DWORD VPSTR;
EXTERN_C LPVOID WINAPI WOWGetVDMPointer(DWORD, DWORD, BOOL);
#include <string.h>
typedef LONG SCODE;
typedef LDT_ENTRY VDMLDT_ENTRY;
typedef struct CThkMgr CThkMgr;
typedef struct IUnknown IUnknown;
typedef DWORD IIDIDX;
typedef unsigned char THOP;
#define THOP_IN 0x40
#define THOP_OUT 0x80
#define THOP_INOUT (THOP_IN | THOP_OUT)
#define CCHMAXSTRING 0x1000
typedef DWORD (__stdcall * VTBLFN)(DWORD dw);

typedef struct tagSTACK16INFO
{
    BYTE UNALIGNED  *pbStart;
    BYTE UNALIGNED  *pbCurrent;
    int             iDir;
} STACK16INFO;

typedef struct tagSTACK32INFO
{
    BYTE            *pbStart;
    BYTE            *pbCurrent;
} STACK32INFO;

typedef struct tagTHUNKINFO
{
    STACK16INFO     s16;
    STACK32INFO     s32;
    THOP CONST      *pThop;
    VTBLFN          pvfn;
    SCODE           scResult;
    BOOL            fResultThunked;
    DWORD           dwCallerProxy;
    CThkMgr        *pThkMgr;
    IIDIDX          iidx;
    DWORD           dwMethod;
    IUnknown       *this32;
} THUNKINFO;
EXTERN_C DECLSPEC_IMPORT VDMLDT_ENTRY *ExpLdt;
EXTERN_C BYTE g_abLeadTable[256];
EXTERN_C VPVOID WINAPI WOWGlobalLock16(HMEM16);
EXTERN_C VPVOID WINAPI WOWGlobalLockSize16(HMEM16, LPDWORD);
EXTERN_C BOOL WINAPI WOWGlobalUnlock16(HMEM16);
EXTERN_C VPVOID WINAPI WOWGlobalAllocLock16(WORD,DWORD,HMEM16 *);
EXTERN_C HMEM16 WINAPI WOWGlobalUnlockFree16(VPVOID);
EXTERN_C HMEM16 WINAPI WOWGlobalFree16(HMEM16);
#define thkAssert(value) ((void)0)
#define thkDebugOut(args) ((void)0)
C_ASSERT(sizeof(THUNKINFO)==56);
C_ASSERT(FIELD_OFFSET(THUNKINFO,scResult)==28);
C_ASSERT(sizeof(OBJECTDESCRIPTOR)==52);
C_ASSERT(FIELD_OFFSET(OBJECTDESCRIPTOR, clsid)==4);
C_ASSERT(FIELD_OFFSET(OBJECTDESCRIPTOR, dwDrawAspect)==20);
C_ASSERT(FIELD_OFFSET(OBJECTDESCRIPTOR, sizel)==24);
C_ASSERT(FIELD_OFFSET(OBJECTDESCRIPTOR, pointl)==32);
C_ASSERT(FIELD_OFFSET(OBJECTDESCRIPTOR, dwStatus)==40);
C_ASSERT(FIELD_OFFSET(OBJECTDESCRIPTOR, dwFullUserTypeName)==44);
C_ASSERT(FIELD_OFFSET(OBJECTDESCRIPTOR, dwSrcOfCopy)==48);
EXTERN_C HGLOBAL WINAPI ConvertObjDescriptor(HANDLE,UINT);
EXTERN_C HGLOBAL WINAPI wow_ole_convert_descriptor(HANDLE,UINT);
typedef void *(*ALLOCROUTINE)(UINT cb);
typedef void (*FREEROUTINE)(void *pv, UINT cb);
/* XP com/ole32/ih/utils.h:1620-1637: native OLE32 DLL ABI. */
typedef struct
{
    UINT cbConvertSize;
    UINT cchDrvName;
    UINT cchDevName;
    UINT cchPortName;
} DVTDINFO, *PDVTDINFO;

EXTERN_C HRESULT WINAPI UtGetDvtd16Info(DVTARGETDEVICE const UNALIGNED *pdvtd16,
                                   PDVTDINFO pdvtdInfo);
EXTERN_C HRESULT WINAPI UtConvertDvtd16toDvtd32(DVTARGETDEVICE const UNALIGNED *pdvtd16,
                                           DVTDINFO const *pdvtdInfo,
                                           DVTARGETDEVICE *pdvtd32);
EXTERN_C HRESULT WINAPI UtGetDvtd32Info(DVTARGETDEVICE const *pdvtd32,
                                   PDVTDINFO pdvtdInfo);
EXTERN_C HRESULT WINAPI UtConvertDvtd32toDvtd16(DVTARGETDEVICE const *pdvtd32,
                                           DVTDINFO const *pdvtdInfo,
                                           DVTARGETDEVICE UNALIGNED *pdvtd16);
C_ASSERT(sizeof(DVTDINFO)==16);
SHORT ClampLongToShort(LONG);
CHAR *GetStringPtr16(THUNKINFO *, VPVOID, UINT, UINT *);
#endif

/* Original thop.hxx declaration notice:
 * Microsoft Windows. Copyright (C) Microsoft Corporation, 1992 - 1994.
 * OBJECTDESCRIPTOR fields originate in the pinned generated SDK oleidl.h.
 * Provenance and exact upstream hashes: OPENNT-HOST-297 evidence. */
