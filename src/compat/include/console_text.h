#pragma once
#include <windows.h>
#include "console_video.h"
#include "host_context.h"
BOOL NtvdmConsoleTextRequested(BOOL *);
BOOL NtvdmConsoleUpdateText(HPALETTE);
BOOL NtvdmConsoleUpdateTextConfiguration(HPALETTE);
void NtvdmConsoleTextColours(const PALETTEENTRY *);
BOOL ntvdm_console_video_async(BOOL);
BOOL ntvdm_console_text_palette(PALETTEENTRY *);
BOOL ntvdm_console_publish_video(const console_video_description *,const void *,size_t);
int ntvdm_console_window_query(DWORD,LONG *);
