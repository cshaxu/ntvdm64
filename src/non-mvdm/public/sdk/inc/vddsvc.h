/*++

Copyright (c) 1992-1999 Microsoft Corporation

Module Name:

    VDDSVC.H

Abstract:

    Include file contains VDM services provided for installable VDDs.

--*/

/**
 * This file contains VDM services prototype defintions only; their
 * related structures and macros are defined in NT_VDD.H.
 * If we have not included the file yet, include it and set a signal
 * to tell anybody the fact.
**/

#if _MSC_VER > 1000
#pragma once
#endif

#ifndef _NT_VDD
#include "nt_vdd.h"
#define _NT_VDD
#endif

/** Memory Accessing services **/

#define GetVDMPointer(Address, Size, Mode) Sim32GetVDMPointer(\
						Address, Size, Mode)

#define FreeVDMPointer(Address, Size, Buffer, Mode) Sim32FreeVDMPointer(\
					   Address, Size, Buffer, Mode)

#define Sim32FreeVDMPointer(address, size, buffer, mode) TRUE

/** memory address manipulation functions **/

#define Sim32GetVDMPointer(address, size, mode) MGetVdmPointer(address,\
                                                               size, mode)

PBYTE
MGetVdmPointer(
 ULONG	 Address,
 ULONG	 Size,
 UCHAR   ProtectedMode
);

/** Register manipulation functions **/

USHORT  getAX(VOID);
USHORT  getBX(VOID);
USHORT  getCX(VOID);
USHORT  getDX(VOID);
USHORT  getSP(VOID);
USHORT  getSS(VOID);
USHORT  getES(VOID);
USHORT	getMSW(VOID);

VOID    WINAPI setAX(USHORT);
VOID    setBX(USHORT);
VOID    setCX(USHORT);
VOID    setCF(ULONG);

/* end of VDDSVC.H */
