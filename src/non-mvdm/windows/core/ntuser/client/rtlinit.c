/****************************** Module Header ******************************\
* Module Name: rtlinit.c
*
* Copyright (c) 1985 - 1999, Microsoft Corporation
*
* This module contains all the init code for the USERRTL.DLL.  When the DLL is
* dynlinked its initialization procedure (UserRtlDllInitialize) is called by
* the loader.
*
* History:
* 14-Jan-1991 mikeke
\***************************************************************************/

#define MOVE_TO_RTL

#include "wow_client_user_env.h"
#include "wow_user_capture_bindings.h"
#pragma hdrstop


/**************************************************************************\
* RtlCaptureAnsiString
*
* Converts a NULL-terminated ANSI string into a counted
* unicode string.
*
* 03-22-95 JimA         Created.
\**************************************************************************/

BOOL RtlCaptureAnsiString(
    PIN_STRING pstr,
    LPCSTR psz,
    BOOL fForceAlloc)
{
    int cbSrc;
    int cbDst;

    pstr->fAllocated = FALSE;
    if (psz) {
        cbSrc = strlen(psz) + 1;
        if (cbSrc > MAXUSHORT) {
            RIPMSG0(RIP_WARNING, "String too long for standard string");
            return FALSE;
        }

        /*
         * If the allocation is forced or if the string is
         * too long to fit in the TEB, allocate a buffer.
         * Otherwise, store the result in the TEB.
         */
        if (fForceAlloc ||
                cbSrc > (STATIC_UNICODE_BUFFER_LENGTH / sizeof(WCHAR))) {
            pstr->strCapture.Buffer = RtlAllocateHeap(pUserHeap,
                    0, cbSrc * sizeof(WCHAR));
            if (pstr->strCapture.Buffer == NULL)
                return FALSE;
            pstr->fAllocated = TRUE;
            pstr->pstr = &pstr->strCapture;
            pstr->strCapture.MaximumLength = (USHORT)(cbSrc * sizeof(WCHAR));
        } else {
            pstr->pstr = &NtCurrentTeb()->StaticUnicodeString;
        }

        /*
         * Convert the string to Unicode
         */
        if (RtlMultiByteToUnicodeN(pstr->pstr->Buffer,
                (ULONG)pstr->pstr->MaximumLength, &cbDst,
                (LPSTR)psz, cbSrc)) {
            RIPMSG0(RIP_WARNING, "Unicode conversion failed");
            if (pstr->fAllocated) {
                RtlFreeHeap(pUserHeap, 0, pstr->strCapture.Buffer);
                pstr->fAllocated = FALSE;
            }
            return FALSE;
        }
        pstr->pstr->Length = (USHORT)cbDst - sizeof(WCHAR);
    } else {
        pstr->pstr = &pstr->strCapture;
        pstr->strCapture.Length = pstr->strCapture.MaximumLength = 0;
        pstr->strCapture.Buffer = NULL;
    }
    return TRUE;
}
