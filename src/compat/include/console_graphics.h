#pragma once
#include "../console/publication_interface.h"
typedef struct compat_console_graphics compat_console_graphics;
compat_console_graphics *compat_console_graphics_create(void);
void compat_console_graphics_destroy(compat_console_graphics *);
DWORD compat_console_graphics_attach_publisher(compat_console_graphics *,compat_console_worker_base_publication *);
void compat_console_graphics_v7_pointer(const unsigned char *,unsigned short,unsigned short,BOOL);
void ntvdm_console_graphics_begin_update(void);
void ntvdm_console_graphics_end_update(void);
BOOL compat_console_graphics_show_cursor(compat_console_graphics *,HANDLE,BOOL,LONG *);
#include "../console/console_video_interface.h"
compat_console_graphics *compat_console_graphics_context(void);
int compat_console_graphics_invalidate(HANDLE,const SMALL_RECT *);
int compat_console_graphics_palette(HANDLE,HPALETTE,UINT);
HANDLE WINAPI MvdmCreateConsoleScreenBuffer(DWORD,DWORD,const SECURITY_ATTRIBUTES *,DWORD,void *);
BOOL WINAPI MvdmCloseConsoleHandle(HANDLE);
BOOL WINAPI MvdmSetConsoleActiveScreenBuffer(HANDLE);
BOOL MvdmSelectConsoleTextBuffer(HANDLE,BOOL);
