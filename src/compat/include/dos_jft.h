#pragma once
static __inline BOOL DemMapJft(PBYTE fields,WORD *length,ULONG *table,PBYTE *mapped)
{
    if(!fields)return FALSE;
    memcpy(length,fields,sizeof(*length));
    memcpy(table,fields+sizeof(*length),sizeof(*table));
    if(!*length||LOWORD(*table)+*length>0x10000UL)return FALSE;
    if(mapped){
        *mapped=Sim32GetVDMPointer(*table,0,0);
        if(!*mapped)return FALSE;
        /* A flat alias is valid only while all pages share consecutive backing. */
        ULONG first=4096-(((HIWORD(*table)<<4)+LOWORD(*table))&4095);
        for(ULONG i=first;i<*length;i+=4096)
            if(Sim32GetVDMPointer(*table+i,0,0)!=*mapped+i)return FALSE;
    }
    return TRUE;
}
static __inline SHORT DemFreeJftSlot(ULONG table,WORD count,PBYTE *slot)
{
    for(ULONG i=0;i<count && i<0x8000;){
        PBYTE p=Sim32GetVDMPointer(table+i,0,0);
        if(!p)return -ERROR_INVALID_HANDLE;
        ULONG n=min(count-i,16-((table+i)&15));
        *slot=memchr(p,0xff,n);
        if(*slot)return (SHORT)(i+(*slot-p));
        i+=n;
    }
    return -ERROR_TOO_MANY_OPEN_FILES;
}
