/* Translate WOW clipboard descriptors between locked Win16 blocks and host HGLOBALs. */
#include <windows.h>
#include <oleidl.h>
#include <wownt32.h>
#include <string.h>
C_ASSERT(sizeof(OBJECTDESCRIPTOR) == 52);
C_ASSERT(FIELD_OFFSET(OBJECTDESCRIPTOR, dwFullUserTypeName) == 44);
C_ASSERT(FIELD_OFFSET(OBJECTDESCRIPTOR, dwSrcOfCopy) == 48);
extern __declspec(dllimport) LDT_ENTRY *ExpLdt;

/* Only locked global data, never arbitrary far pointers. */
static BYTE *guest_block(DWORD vp, DWORD *bytes, BOOL writing)
{
    WORD selector = HIWORD(vp);
    DWORD offset = LOWORD(vp), type, last;
    LDT_ENTRY *entry;
    if (!(selector & 4) || !ExpLdt) return NULL;
    entry = &ExpLdt[selector >> 3];
    type = entry->HighWord.Bits.Type;
    if ((type & 0x1c) != 0x10 || (writing && !(type & 2))) return NULL;
    if (!entry->HighWord.Bits.Pres) {
        (void)WOWGetVDMPointer(vp, 1, TRUE);
        if (!ExpLdt) return NULL;
        entry = &ExpLdt[selector >> 3];
        type = entry->HighWord.Bits.Type;
        if (!entry->HighWord.Bits.Pres || (type & 0x1c) != 0x10 ||
            (writing && !(type & 2))) return NULL;
    }
    last = entry->LimitLow | ((DWORD)entry->HighWord.Bits.LimitHi << 16);
    if (entry->HighWord.Bits.Granularity) last = (last << 12) | 4095;
    last = min(last, 65535u);
    if (offset > last) return NULL;
    if (writing && *bytes > last - offset + 1) return NULL;
    *bytes = min(*bytes, last - offset + 1);
    if (*bytes < sizeof(OBJECTDESCRIPTOR)) return NULL;
    return WOWGetVDMPointer(vp, *bytes, TRUE);
}

/* XP allocates two output bytes per input byte or WCHAR including NUL.
   A DBCS trail byte can also be a lead byte. Stop at the first NUL. */
static DWORD field_count(const BYTE *p, DWORD bytes, BOOL ansi)
{
    DWORD i, maxCount = min(4096u, ansi ? bytes : bytes / 2);
    if (!ansi) {
        for (i = 0; i < maxCount; ++i)
            if (!((const WCHAR UNALIGNED *)p)[i]) return i + 1;
    } else {
        const BYTE *end = memchr(p, 0, maxCount);
        if (end) return (DWORD)(end - p) + 1;
    }
    return 0;
}

HGLOBAL WINAPI wow_ole_convert_descriptor(HANDLE memory, UINT toHost)
{
    OBJECTDESCRIPTOR header;
    DWORD offsets[2], count[2] = {0}, total = sizeof(header), n = 0, vp = 0;
    DWORD i, cp = AreFileApisANSI() ? CP_ACP : CP_OEMCP;
    BYTE *input, *output;
    HGLOBAL result = NULL, host = NULL;
    WORD guest = 0;
    if (!memory || toHost > 1) return NULL;
    if (toHost) {
        vp = WOWGlobalLockSize16((WORD)(UINT_PTR)memory, &n);
        if (!vp) return NULL;
        input = guest_block(vp, &n, FALSE);
    } else {
        n = GlobalSize(memory);
        if (n < sizeof(header)) return NULL;
        input = GlobalLock(memory);
        if (!input) return NULL;
    }
    if (!input) goto done;
    memcpy(&header, input, sizeof(header));
    offsets[0] = header.dwFullUserTypeName;
    offsets[1] = header.dwSrcOfCopy;
    for (i = 0; i < 2; ++i) {
        if (!offsets[i]) continue;
        if (offsets[i] >= n) goto done;
        count[i] = field_count(input + offsets[i], n - offsets[i], toHost);
        if (!count[i]) goto done;
        total += 2 * count[i];
    }
    if (toHost) {
        host = GlobalAlloc(GMEM_MOVEABLE, total);
        if (!host) goto done;
        output = GlobalLock(host);
        if (!output) { GlobalFree(host); goto done; }
    } else {
        vp = WOWGlobalAllocLock16(GMEM_MOVEABLE, total, &guest);
        if (!vp) goto done;
        output = guest_block(vp, &total, TRUE);
        if (!output) { WOWGlobalUnlockFree16(vp); goto done; }
    }
    header.cbSize = total;
    header.dwFullUserTypeName = count[0] ? sizeof(header) : 0;
    header.dwSrcOfCopy = count[1] ? sizeof(header) + 2 * count[0] : 0;
    memcpy(output, &header, sizeof(header));
    for (i = 0; i < 2; ++i) {
        BYTE *dst;
        if (!count[i]) continue;
        dst = output + sizeof(header) + (i ? 2 * count[0] : 0);
        if (toHost) {
            if (!MultiByteToWideChar(cp, 0, (LPCSTR)(input + offsets[i]),
                    count[i], (LPWSTR)dst, count[i])) goto release;
        } else if (!WideCharToMultiByte(cp, 0, (LPCWSTR)(input + offsets[i]),
                count[i], (LPSTR)dst, 2 * count[i], NULL, NULL)) goto release;
    }
    result = toHost ? host : (HGLOBAL)(UINT_PTR)guest;
release:
    if (toHost) {
        GlobalUnlock(host);
        if (!result) GlobalFree(host);
    } else if (result) WOWGlobalUnlock16(guest);
    else WOWGlobalUnlockFree16(vp);
done:
    if (toHost) WOWGlobalUnlock16((WORD)(UINT_PTR)memory);
    else GlobalUnlock(memory);
    return result;
}
