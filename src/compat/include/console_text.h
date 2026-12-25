#pragma once
#include <windows.h>
#include "../console/console_video_interface.h"
#include "host_context.h"
BOOL NtvdmConsoleTextRequested(BOOL *);
BOOL NtvdmConsoleUpdateText(HPALETTE);
BOOL NtvdmConsoleUpdateTextConfiguration(HPALETTE);
void NtvdmConsoleTextColours(const PALETTEENTRY *);
BOOL ntvdm_console_video_async(BOOL);
BOOL compat_console_text_palette(PALETTEENTRY *);
BOOL compat_console_publish_video(const compat_console_video_description *,const void *,size_t);
