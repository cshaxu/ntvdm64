#include "include/base_capture.h"

/* BaseClient keeps the fields until the synchronous reply or final retry.
 * Only the fields are copied into RPC messages. No CSR pointer table travels. */
struct _CSR_CAPTURE_HEADER {
    BYTE *next;
    SIZE_T remaining;
};

struct _CSR_CAPTURE_HEADER *NTAPI CsrAllocateCaptureBuffer(ULONG fields, ULONG bytes)
{
    struct _CSR_CAPTURE_HEADER *capture;
    SIZE_T padding = sizeof(void *) - 1;
    SIZE_T capacity;
    if (bytes > MAXLONG - sizeof(*capture) ||
        fields > (MAXLONG - sizeof(*capture) - bytes) / padding) return NULL;
    capacity = bytes + fields * padding;
    capture = HeapAlloc(GetProcessHeap(), 0, sizeof(*capture) + capacity);
    if (capture) {
        capture->next = (BYTE *)(capture + 1);
        capture->remaining = capacity;
    }
    return capture;
}

ULONG NTAPI CsrAllocateMessagePointer(struct _CSR_CAPTURE_HEADER *capture, ULONG length, PVOID *field)
{
    ULONG mask = sizeof(void *) - 1;
    ULONG aligned;
    *field = NULL;
    if (!length || length >= MAXLONG) return 0;
    aligned = (length + mask) & ~mask;
    if (aligned > capture->remaining) return 0;
    *field = capture->next;
    capture->next += aligned;
    capture->remaining -= aligned;
    return aligned;
}

VOID NTAPI CsrFreeCaptureBuffer(struct _CSR_CAPTURE_HEADER *capture)
{
    HeapFree(GetProcessHeap(), 0, capture);
}
