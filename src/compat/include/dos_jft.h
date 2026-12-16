static ULONG DemJftSpan(ULONG address)
{
    return 4096 - (((HIWORD(address) << 4) + LOWORD(address)) & 4095);
}

/* Map the two JFT fields in the same aligned PSP paragraph. Only legacy
 * callers asking for the table base require contiguous host backing. */
static BOOL DemMapJft(const BYTE *fields, WORD *length, ULONG *table, PBYTE *flat)
{
    ULONG next;
    if (!fields) return FALSE;
    *length = *(const UNALIGNED WORD *)fields;
    *table = *(const UNALIGNED ULONG *)(fields + sizeof(WORD));
    if (!flat) return TRUE;

    *flat = Sim32GetVDMPointer(*table, 0, 0);
    if (!*flat) return FALSE;
    for (next = DemJftSpan(*table); next < *length; next += 4096)
        if (Sim32GetVDMPointer(*table + next, 0, 0) != *flat + next)
            return FALSE;
    return TRUE;
}

static SHORT DemFreeJftSlot(ULONG table, WORD length, PBYTE *slot)
{
    ULONG first, count, limit = min(length, MAXSHORT + 1UL);
    for (first = 0; first < limit; first += count) {
        ULONG span = DemJftSpan(table + first);
        PBYTE page = Sim32GetVDMPointer(table + first, 0, 0);
        if (!page) return -ERROR_INVALID_HANDLE;
        count = min(span, limit - first);
        *slot = memchr(page, 0xff, count);
        if (*slot) return (SHORT)(first + (*slot - page));
    }
    return -ERROR_TOO_MANY_OPEN_FILES;
}
