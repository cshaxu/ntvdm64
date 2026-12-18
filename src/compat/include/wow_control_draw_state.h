#ifndef WOW_CONTROL_DRAW_STATE_H
#define WOW_CONTROL_DRAW_STATE_H
#include <windows.h>
#include "wow_button_resources.h"

/* OPENNT-HOST-116: resources only. The original DrawStateW owns effects. */
typedef struct wow_control_draw_context {
    HDC gray_dc, bits_dc;
    HGDIOBJ original_gray_bitmap;
    HBITMAP owned_gray_bitmap;
    int gray_width, gray_height;
    wow_button_resources atlas;
    /* Borrowed XP inputs for this invocation. */
    struct tagOEMBITMAPINFO *oembmi;
    UINT BitCount;
    HBRUSH hbrGray;
} wow_control_draw_context;
extern __declspec(thread) wow_control_draw_context *wow_control_draw_current;
/* Release even after partial creation. The caller owns the zeroed scope. */
BOOL WINAPI wow_control_draw_create(wow_control_draw_context *, UINT);
void WINAPI wow_control_draw_release(wow_control_draw_context *);
BOOL WINAPI wow_control_draw_state(HDC, HBRUSH, DRAWSTATEPROC,
    LPARAM, WPARAM, int, int, int, int, UINT);
#include "compat/include/wow_icon_size.h"
BOOL WINAPI wow_control_atlas_blit(HDC, int, int, int, int, int, int, DWORD);
HGDIOBJ WINAPI wow_control_draw_select(HDC, HGDIOBJ);
#endif
