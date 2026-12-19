/*****************************************************************************\
* Copyright (C) Microsoft Corporation, 1990-1999
* PTYPES32.H - PORTABILITY MAPPING HEADER FILE
*
* This file provides types for 16/32 bit portable code.
\*****************************************************************************/

#if _MSC_VER > 1000
#pragma once
#endif

#include <setjmp.h>

/* TYPES: */

#define    HUGE_T
typedef    DWORD        VERSION        ;

/* PRAGMAS */

#define _LOADDS
#define _EXPORT

#define WF_PMODE        0x0001      /* from winkrnl.h */
#define WF_CPU286       0x0002
#define WF_CPU386       0x0004
#define WF_CPU486       0x0008
#define WF_STANDARD     0x0010
#define WF_WIN286       0x0010
#define WF_ENHANCED     0x0020
#define WF_WIN386       0x0020
#define WF_CPU086       0x0040
#define WF_CPU186       0x0080
#define WF_LARGEFRAME   0x0100
#define WF_SMALLFRAME   0x0200
#define WF_80x87        0x0400

/* DEFINITIONS */

#define TF_FORCEDRIVE       (BYTE)0x80
