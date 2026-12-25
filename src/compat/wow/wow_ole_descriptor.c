#include <windows.h>
#include <oleidl.h>
#include <wownt32.h>
extern DECLSPEC_IMPORT LDT_ENTRY *ExpLdt;

static OBJECTDESCRIPTOR *compat_wow_guest_block(DWORD address, DWORD size, BOOL output) {
    WORD selector = HIWORD(address);
    if (!size || !ExpLdt || !(selector & 4)) return NULL;
    LDT_ENTRY *entry = ExpLdt + (selector >> 3);
    DWORD type = entry->HighWord.Bits.Type;
    if (!entry->HighWord.Bits.Pres || (type & 0x1c) != 0x10 || (output && !(type & 2))) return NULL;
    DWORD last = MAKELONG(entry->LimitLow,entry->HighWord.Bits.LimitHi);
    if (entry->HighWord.Bits.Granularity) last = (last << 12) | 0xfff;
    if (size-1 > last || LOWORD(address) > last-(size-1)) return NULL;
    return WOWGetVDMPointer(address,size,TRUE);
}
static HGLOBAL compat_wow_convert_names(const OBJECTDESCRIPTOR *source,DWORD capacity,BOOL wide) {
    if (!source || capacity < sizeof *source || source->cbSize > capacity || source->cbSize < sizeof *source)
        return NULL;
    OBJECTDESCRIPTOR header = *source;
    DWORD *fields[] = {&header.dwFullUserTypeName,&header.dwSrcOfCopy};
    const void *names[2] = {NULL};
    int counts[2] = {0};
    header.cbSize = sizeof header;
    for (int i = 0; i < 2; ++i) {
        DWORD offset = *fields[i];
        if (!offset) continue;
        if (offset < sizeof header || offset >= capacity || (!wide && (offset & 1))) return NULL;
        names[i] = (const BYTE *)source+offset;
        size_t bound = min(4096u,(capacity-offset)/(wide ? 1u : 2u));
        size_t n = wide ? strnlen(names[i],bound) : wcsnlen(names[i],bound);
        if (n == bound) return NULL;
        counts[i] = (int)n+1;
        *fields[i] = header.cbSize;
        header.cbSize += 2*counts[i];
    }
    DWORD address = 0;
    WORD id = 0;
    HGLOBAL h = NULL;
    OBJECTDESCRIPTOR *dest;
    if (wide) {
        h = GlobalAlloc(GMEM_MOVEABLE,header.cbSize);
        dest = h ? GlobalLock(h) : NULL;
    } else {
        address = WOWGlobalAllocLock16(GMEM_MOVEABLE,header.cbSize,&id);
        dest = compat_wow_guest_block(address,header.cbSize,TRUE);
    }
    BOOL ok = dest != NULL;
    if (ok) {
        ZeroMemory(dest,header.cbSize);
        *dest = header;
        UINT cp = AreFileApisANSI() ? CP_ACP : CP_OEMCP;
        for (int i = 0; i < 2 && ok; ++i) {
            int n = counts[i];
            if (!n) continue;
            void *out = (PBYTE)dest+*fields[i];
            ok = wide ? MultiByteToWideChar(cp,0,names[i],n,out,n)
                      : WideCharToMultiByte(cp,0,names[i],n,out,2*n,NULL,NULL);
        }
    }
    if (wide) {
        if (dest) GlobalUnlock(h);
        if (h && !ok) GlobalFree(h);
    } else if (ok) {
        WOWGlobalUnlock16(id);
        h = (HGLOBAL)(ULONG_PTR)id;
    } else if (address) WOWGlobalUnlockFree16(address);
    return ok ? h : NULL;
}
HGLOBAL WINAPI wow_ole_convert_descriptor(HANDLE input,UINT wide) {
    if (!input || wide > 1) return NULL;
    if (wide) {
        DWORD size;
        DWORD vp = WOWGlobalLockSize16(LOWORD(input),&size);
        if (!vp) return NULL;
        HGLOBAL out = compat_wow_convert_names(compat_wow_guest_block(vp,size,FALSE),size,TRUE);
        WOWGlobalUnlock16(LOWORD(input));
        return out;
    }
    const OBJECTDESCRIPTOR *src = GlobalLock(input);
    if (!src) return NULL;
    HGLOBAL out = compat_wow_convert_names(src,(DWORD)GlobalSize(input),FALSE);
    GlobalUnlock(input);
    return out;
}
