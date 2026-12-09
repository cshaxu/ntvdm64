/* Test-only BIOS boundary observation; preserve original execution. */
#define disk_io setup_original_disk_io
#include "../../../src/mvdm-host/softpc.new/base/disks/diskbios.c"
#undef disk_io
#include <windows.h>
#include "setup_disk_trace.h"
void disk_io(void)
{
    setup_record("disk_io enter AX=%04x BX=%04x CX=%04x DX=%04x ES=%04x",getAX(),getBX(),getCX(),getDX(),getES());
    setup_original_disk_io();
    setup_record("disk_io leave AX=%04x CF=%u",getAX(),getCF());
}
