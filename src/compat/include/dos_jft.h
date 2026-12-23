#pragma once
static __inline BOOL DemMapJft(PBYTE p,WORD *size,ULONG *farptr,PBYTE *flat)
{
    if(!p)return FALSE;
    memcpy(size,p,sizeof(WORD));
    memcpy(farptr,p+sizeof(WORD),sizeof(ULONG));
    if(!*size || *size+LOWORD(*farptr)>65536)return FALSE;
    if(!flat)return TRUE;
    *flat=Sim32GetVDMPointer(*farptr,0,0);
    if(!*flat)return FALSE;
    ULONG addr=HIWORD(*farptr)*16u+LOWORD(*farptr);
    for(ULONG n=4096-(addr%4096);n<*size;n+=4096)
        if(*flat+n!=Sim32GetVDMPointer(*farptr+n,0,0))return FALSE;
    return TRUE;
}
static __inline SHORT DemFreeJftSlot(ULONG base,WORD size,PBYTE *slot)
{
    ULONG i=0;
    while(i<min(size,32768u)){
        PBYTE block=Sim32GetVDMPointer(base+i,0,0);
        if(!block)return -ERROR_INVALID_HANDLE;
        ULONG span=min(16-(base+i)%16,size-i);
        *slot=memchr(block,255,span);
        if(*slot)return (SHORT)(i+(*slot-block));
        i+=span;
    }
    return -ERROR_TOO_MANY_OPEN_FILES;
}
