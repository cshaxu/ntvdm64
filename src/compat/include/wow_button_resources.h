#ifndef WOW_BUTTON_RESOURCES_H
#define WOW_BUTTON_RESOURCES_H
#include <windows.h>
#include <winternl.h>
struct tagOEMBITMAPINFO;
/* Prepared once by USER at image attach. GDI uses only the drawing
 * parameters, never the private OEMBITMAPINFO layout. */
typedef struct wow_button_atlas {
    struct tagOEMBITMAPINFO *images;
    int size;
    struct { WORD type, state; } rows[16];
} wow_button_atlas;
extern wow_button_atlas wow_button_glyphs;

/* Caller-owned derived resources. No HWND, private host pointer or cache. */
typedef struct wow_button_resources {
    UINT BitCount; /* Scoped host display input, not atlas allocation state. */
    struct tagOEMBITMAPINFO *bm;
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ previous_bitmap;
    BOOL complete; /* Entire atlas prepared by the explicit ready operation. */
} wow_button_resources;
/* Start with a zeroed scope. Release before reinitializing it. */
BOOL WINAPI wow_button_resources_initialize(wow_button_resources *);
BOOL WINAPI wow_button_resources_ready(wow_button_resources *);
void WINAPI wow_button_resources_release(wow_button_resources *);
BOOL WINAPI wow_button_resources_blit(wow_button_resources *, HDC,
    int, int, int, int, int, int, DWORD);
#endif
