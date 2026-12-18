#ifndef NTVDM_BASE_CAPTURE_H
#define NTVDM_BASE_CAPTURE_H

#include <windows.h>

/* Local scratch only. Keep the XP call shape without binding system CSR. */
struct _CSR_CAPTURE_HEADER;
#define CsrAllocateCaptureBuffer NtvdmAllocateCaptureBuffer
#define CsrAllocateMessagePointer NtvdmAllocateMessagePointer
#define CsrFreeCaptureBuffer NtvdmFreeCaptureBuffer
struct _CSR_CAPTURE_HEADER *NTAPI CsrAllocateCaptureBuffer(ULONG, ULONG);
ULONG NTAPI CsrAllocateMessagePointer(struct _CSR_CAPTURE_HEADER *, ULONG, PVOID *);
VOID NTAPI CsrFreeCaptureBuffer(struct _CSR_CAPTURE_HEADER *);

#endif
