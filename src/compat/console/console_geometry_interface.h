#pragma once
#include <windows.h>
static inline SHORT compat_console_return_height(SHORT lines)
{ return lines>=47?50:lines>=36?43:lines>=27?28:lines>=24?25:22; }
/* Candidate only. The VM BIOS confirms row count and glyph height before commit. */
static inline unsigned compat_console_row_font_height(unsigned old_rows,unsigned old_height,unsigned new_rows)
{
    unsigned scanlines=old_rows*old_height;
    unsigned height=new_rows?scanlines/new_rows:0;
    return height && height<=32 && (scanlines+1)/height==new_rows?height:old_height;
}
