#pragma once
#include "publication.h"
typedef struct ntvdm_console_graphics ntvdm_console_graphics;
ntvdm_console_graphics *ntvdm_console_graphics_create(void);
void ntvdm_console_graphics_destroy(ntvdm_console_graphics *);
DWORD ntvdm_console_graphics_attach_publisher(ntvdm_console_graphics *,worker_base_publication *);
void ntvdm_console_graphics_v7_pointer(const unsigned char *,unsigned short,unsigned short,BOOL);
void ntvdm_console_graphics_begin_update(void);
void ntvdm_console_graphics_end_update(void);
BOOL graphics_show_cursor(ntvdm_console_graphics *,HANDLE,BOOL,LONG *);
#include "console_video.h"
ntvdm_console_graphics *ntvdm_console_graphics_context(void);
int ntvdm_console_graphics_invalidate(HANDLE,const SMALL_RECT *);
int ntvdm_console_graphics_palette(HANDLE,HPALETTE,UINT);
HANDLE WINAPI MvdmCreateConsoleScreenBuffer(DWORD,DWORD,const SECURITY_ATTRIBUTES *,DWORD,void *);
BOOL WINAPI MvdmCloseConsoleHandle(HANDLE);
BOOL WINAPI MvdmSetConsoleActiveScreenBuffer(HANDLE);
BOOL MvdmSelectConsoleTextBuffer(HANDLE,BOOL);
