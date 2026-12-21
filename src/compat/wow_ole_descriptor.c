#include <windows.h>
#include <oleidl.h>
#include <wownt32.h>

extern DECLSPEC_IMPORT LDT_ENTRY *ExpLdt;

static OBJECTDESCRIPTOR *mapped(DWORD vp, DWORD bytes, BOOL write)
{
    WORD sel = HIWORD(vp);
    if (!(sel & 4) || !ExpLdt || !bytes) return NULL;
    LDT_ENTRY e = ExpLdt[sel >> 3];
    DWORD limit = e.LimitLow | (e.HighWord.Bits.LimitHi << 16);
    if (e.HighWord.Bits.Granularity) limit = (limit << 12) | 4095;
    if (!e.HighWord.Bits.Pres || (e.HighWord.Bits.Type & 28) != 16 ||
        (write && !(e.HighWord.Bits.Type & 2)) || LOWORD(vp) > limit ||
        bytes - 1 > limit - LOWORD(vp)) return NULL;
    return WOWGetVDMPointer(vp, bytes, TRUE);
}

HGLOBAL WINAPI wow_ole_convert_descriptor(HANDLE handle, UINT toWide)
{
    if (!handle || toWide > 1) return NULL;
    DWORD cap, vp = 0;
    WORD guest = LOWORD(handle), output = 0;
    HGLOBAL allocated = NULL, result = NULL;
    OBJECTDESCRIPTOR *src, *dst;
    if (toWide) {
        vp = WOWGlobalLockSize16(guest, &cap);
        if (!vp) return NULL;
        src = mapped(vp, cap, FALSE);
    } else {
        cap = (DWORD)GlobalSize(handle);
        src = GlobalLock(handle);
        if (!src) return NULL;
    }
    if (!src || cap < sizeof(*src) || src->cbSize < sizeof(*src) || src->cbSize > cap) goto done;
    /* Win16 producers can leave cbSize at its pre-conversion value. Bound names by the locked allocation. */
    DWORD offsets[2] = {src->dwFullUserTypeName, src->dwSrcOfCopy};
    DWORD lengths[2] = {0}, total = sizeof(*src);
    for (int i = 0; i < 2; ++i) {
        DWORD off = offsets[i];
        if (!off) continue;
        if (off < sizeof(*src) || off >= cap || (!toWide && off % 2)) goto done;
        void *p = (BYTE *)src + off;
        DWORD max = min(4096, (cap - off) / (toWide ? 1 : 2));
        DWORD n = toWide ? strnlen(p, max) : wcsnlen(p, max);
        if (n == max) goto done;
        lengths[i] = n + 1;
        total += 2 * lengths[i];
    }
    if (toWide) {
        allocated = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, total);
        dst = GlobalLock(allocated);
    } else {
        vp = WOWGlobalAllocLock16(GMEM_MOVEABLE, total, &output);
        dst = mapped(vp, total, TRUE);
        if (dst) ZeroMemory(dst, total);
    }
    if (!dst) goto done;
    *dst = *src;
    dst->cbSize = total;
    dst->dwFullUserTypeName = lengths[0] ? sizeof(*dst) : 0;
    dst->dwSrcOfCopy = lengths[1] ? sizeof(*dst) + 2 * lengths[0] : 0;
    UINT cp = AreFileApisANSI() ? CP_ACP : CP_OEMCP;
    BYTE *cursor = (BYTE *)(dst + 1);
    for (int i = 0; i < 2; ++i) {
        int n = lengths[i];
        if (!n) continue;
        void *p = (BYTE *)src + offsets[i];
        if (!(toWide ? MultiByteToWideChar(cp, 0, p, n, (WCHAR *)cursor, n)
                    : WideCharToMultiByte(cp, 0, p, n, (char *)cursor, 2*n, NULL, NULL))) goto done;
        cursor += 2 * n;
    }
    result = toWide ? allocated : (HANDLE)(ULONG)output;
done:
    if (toWide) {
        if (allocated) {
            GlobalUnlock(allocated);
            if (!result) GlobalFree(allocated);
        }
        WOWGlobalUnlock16(guest);
    } else {
        if (result) WOWGlobalUnlock16(output);
        else if (vp) WOWGlobalUnlockFree16(vp);
        GlobalUnlock(handle);
    }
    return result;
}
