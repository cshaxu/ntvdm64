/* Diagnostic wrapper of the actual product owner. */
#define demIOCTL setup_original_demIOCTL
#include "../../../src/mvdm-host/dos/dem/demioctl.c"
#undef demIOCTL
#include "setup_disk_trace.h"
VOID demIOCTL(VOID)
{
    setup_record("demIOCTL enter CS:IP=%04x:%04x AX=%04x BX=%04x CX=%04x DX=%04x DS=%04x",getCS(),getIP(),getAX(),getBX(),getCX(),getDX(),getDS());
    setup_original_demIOCTL();
    setup_record("demIOCTL leave AX=%04x CF=%u",getAX(),getCF());
}
