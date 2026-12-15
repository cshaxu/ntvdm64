/* Private DEM view of a DOS job file table. No mapping survives the VDD call. */
#ifndef COMPAT_DOS_JFT_H
#define COMPAT_DOS_JFT_H

typedef struct {
    ULONG address;
    WORD length;
    PBYTE flat;
} DEM_JFT;

enum { DemPageBytes = 4096 };

static ULONG DemJftSpan(ULONG address)
{
    return DemPageBytes - (((HIWORD(address) << 4) + LOWORD(address)) % DemPageBytes);
}

/* Only callers requesting ppJFT require a contiguous native alias. */
static BOOL DemOpenJft(DEM_JFT *jft, const BYTE *fields, BOOL needFlat)
{
    ULONG offset;
    if (!fields)
        return FALSE;
    jft->length = *(const UNALIGNED WORD *)fields;
    jft->address = *(const UNALIGNED ULONG *)(fields + sizeof(WORD));
    if (!needFlat)
        return TRUE;

    jft->flat = Sim32GetVDMPointer(jft->address, 0, 0);
    for (offset = DemJftSpan(jft->address); offset < jft->length; offset += DemPageBytes) {
        if (Sim32GetVDMPointer(jft->address + offset, 0, 0) != jft->flat + offset)
            return FALSE;
    }
    return jft->flat != NULL;
}

static SHORT DemFreeJftSlot(const DEM_JFT *jft, PBYTE *slot)
{
    ULONG first, count;
    ULONG limit = min(jft->length, MAXSHORT + 1UL);
    for (first = 0; first < limit; first += count) {
        ULONG address = jft->address + first;
        PBYTE page = Sim32GetVDMPointer(address, 0, 0);
        ULONG span = DemJftSpan(address);
        count = min(span, limit - first);
        *slot = memchr(page, 0xff, count);
        if (*slot)
            return (SHORT)(first + (*slot - page));
    }
    return -ERROR_TOO_MANY_OPEN_FILES;
}

/* Return the mapped paragraph and the byte index within it. */
static PBYTE DemJftSlot(const DEM_JFT *jft, SHORT *index)
{
    ULONG slot = jft->address + *index;
    *index = (SHORT)(slot & 15);
    return Sim32GetVDMPointer(slot & ~15UL, 0, 0);
}

#endif
