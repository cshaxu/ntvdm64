/* Diagnostic wrapper of the actual product owner. */
#define demAbsRead setup_original_demAbsRead
#define demAbsWrite setup_original_demAbsWrite
#include "../../../src/mvdm-host/dos/dem/demdasd.c"
#undef demAbsRead
#undef demAbsWrite
#include "setup_disk_trace.h"
VOID demAbsRead(VOID)
{
    setup_record("demAbsRead enter CS:IP=%04x:%04x AX=%04x BX=%04x CX=%04x DX=%04x DS=%04x",getCS(),getIP(),getAX(),getBX(),getCX(),getDX(),getDS());
    if(getCX()==0xffff){
        PDISKIO packet=(PDISKIO)GetVDMAddr(getDS(),getBX());
        setup_record("absolute packet drive=%u sector=%lu count=%u buffer=%04x:%04x",getAL(),packet->StartSector,packet->Sectors,packet->BufferSeg,packet->BufferOff);
    }else setup_record("absolute short drive=%u sector=%u count=%u",getAL(),getDX(),getCX());
    setup_original_demAbsRead();
    setup_record("demAbsRead leave AX=%04x CF=%u",getAX(),getCF());
}
VOID demAbsWrite(VOID)
{
    setup_record("demAbsWrite enter CS:IP=%04x:%04x AX=%04x BX=%04x CX=%04x DX=%04x DS=%04x",getCS(),getIP(),getAX(),getBX(),getCX(),getDX(),getDS());
    if(getCX()==0xffff){
        PDISKIO packet=(PDISKIO)GetVDMAddr(getDS(),getBX());
        setup_record("absolute packet drive=%u sector=%lu count=%u buffer=%04x:%04x",getAL(),packet->StartSector,packet->Sectors,packet->BufferSeg,packet->BufferOff);
    }else setup_record("absolute short drive=%u sector=%u count=%u",getAL(),getDX(),getCX());
    setup_original_demAbsWrite();
    setup_record("demAbsWrite leave AX=%04x CF=%u",getAX(),getCF());
}
