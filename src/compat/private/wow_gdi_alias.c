#include "compat/include/wow_gdi_alias.h"
#include <intrin.h>

enum { capacity=16384, first=WOW_GDI_SYSTEM_COLOR_END/4+1 };
static SRWLOCK lock=SRWLOCK_INIT;
static HANDLE native[capacity];
static WORD buckets[capacity],next[capacity];
static DWORD occupied[capacity/32];
static WORD *position(HANDLE value)
{
    DWORD key=(DWORD)(ULONG_PTR)value;
    WORD *p=&buckets[(key^(key>>16))&(capacity-1)];
    while(*p&&native[*p]!=value)p=&next[*p];
    return p;
}
WORD mvdm_wow_gdi_handle_from_native(HANDLE value)
{
    if(!value)return 0;
    AcquireSRWLockExclusive(&lock);
    WORD *p=position(value),i=*p;
    if(!i){
        occupied[0]|=(1u<<first)-1;
        for(unsigned group=0;group<ARRAYSIZE(occupied);group++){
            DWORD bit;
            if(!_BitScanForward(&bit,~occupied[group]))continue;
            occupied[group]|=1u<<bit;
            *p=i=(WORD)(group*32+bit);
            native[i]=value;next[i]=0;
            break;
        }
    }
    ReleaseSRWLockExclusive(&lock);
    if(!i)SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    return (WORD)(i<<2);
}
HANDLE mvdm_wow_gdi_handle_to_native(WORD alias)
{
    if(!alias)return NULL;
    AcquireSRWLockShared(&lock);
    HANDLE h=native[alias>>2];
    ReleaseSRWLockShared(&lock);
    return h?h:INVALID_HANDLE_VALUE;
}
static void retire(WORD *p)
{
    WORD i=*p;
    if(i){
        *p=next[i];native[i]=NULL;
        occupied[i/32]&=~(1u<<(i%32));
    }
}
void mvdm_wow_gdi_handle_retire(WORD alias)
{
    AcquireSRWLockExclusive(&lock);
    HANDLE h=native[alias>>2];
    if(h)retire(position(h));
    ReleaseSRWLockExclusive(&lock);
}
static void relinquish(HANDLE h)
{
    AcquireSRWLockExclusive(&lock);
    retire(position(h));
    ReleaseSRWLockExclusive(&lock);
}
BOOL mvdm_wow_gdi_delete_object(HGDIOBJ h)
{
    BOOL deleted=DeleteObject(h);
    if(deleted)relinquish(h);
    return deleted;
}
BOOL mvdm_wow_gdi_delete_dc(HDC h)
{
    BOOL deleted=DeleteDC(h);
    if(deleted)relinquish(h);
    return deleted;
}
HMETAFILE mvdm_wow_gdi_close_metafile(HDC h)
{
    HMETAFILE file=CloseMetaFile(h);
    if(file)relinquish(h);
    return file;
}
