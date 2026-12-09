/* Test-only BIOS boundary observation; preserve original execution. */
#define diskette_io setup_original_diskette_io
#include "../../../src/mvdm-host/softpc.new/base/disks/floppy_i.c"
#undef diskette_io
#include <windows.h>
#include "setup_disk_trace.h"
void diskette_io(void)
{
    setup_record("diskette_io enter AX=%04x BX=%04x CX=%04x DX=%04x ES=%04x",getAX(),getBX(),getCX(),getDX(),getES());
    setup_original_diskette_io();
    setup_record("diskette_io leave AX=%04x CF=%u",getAX(),getCF());
}
