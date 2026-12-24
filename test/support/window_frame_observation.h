#ifndef WINDOW_FRAME_OBSERVATION_H
#define WINDOW_FRAME_OBSERVATION_H
#include "kvm/window/worker.h"
#include "lib/window/win32/context.h"
#include "kvm/base/frame_interface.h"

/* ASCII command witnesses use the OEM byte in a VGA bank or a direct scalar. */
static inline char observer_ascii(kvm_types_text_cell cell)
{
    lib_u32 value=kvm_base_text_symbol(cell);
    if(value>=KVM_TYPES_TEXT_GLYPH_BASE)value&=255u;
    return value && value<128u ? (char)value : ' ';
}

/* Test-only, same-bitness observation of the pinned Lib leaf and KVM callback.
 * Never a product IPC or a lock: callers reject changing samples, and actual
 * pixel/input checks remain necessary. Remote pointers are read, not followed
 * by local library functions. */
typedef struct observed_window_frame {
    const void *context;
    const kvm_types_window_frame *address;
    kvm_types_window_frame frame;
    kvm_types_text_frame text;
    kvm_types_window_graphics_frame graphics;
} observed_window_frame;

static BOOL observer_read_bytes(HANDLE process,const void *address,void *output,SIZE_T size)
{
    SIZE_T copied;
    return address && ReadProcessMemory(process,address,output,size,&copied) && copied==size;
}
static BOOL observer_window_state(HANDLE process,HWND window,kvm_window_state *state)
{
    lib_window *leaf=(lib_window *)GetWindowLongPtrW(window,GWLP_USERDATA);
    void *callback;
    return leaf && observer_read_bytes(process,&leaf->context,&callback,sizeof(callback)) &&
        observer_read_bytes(process,callback,state,sizeof(*state)) && state->window==leaf;
}
static BOOL observer_window_frame_read(HANDLE process,HWND window,observed_window_frame *out)
{
    kvm_window_state before,after;
    kvm_types_window_frame check;
    memset(out,0,sizeof(*out));
    if(!observer_window_state(process,window,&before) ||
        !observer_read_bytes(process,before.frame,&out->frame,sizeof(out->frame)))return FALSE;
    out->context=before.window;
    out->address=before.frame;
    if((out->frame.text==NULL)==(out->frame.graphics==NULL))return FALSE;
    if(out->frame.text) {
        if(!observer_read_bytes(process,out->frame.text,&out->text,sizeof(out->text)))return FALSE;
    } else if(!observer_read_bytes(process,out->frame.graphics,&out->graphics,sizeof(out->graphics)))return FALSE;
    return observer_read_bytes(process,out->address,&check,sizeof(check)) &&
        !memcmp(&out->frame,&check,sizeof(check)) &&
        observer_window_state(process,window,&after) &&
        after.component==before.component && after.frame==before.frame &&
        out->context==after.window && after.window==(void *)GetWindowLongPtrW(window,GWLP_USERDATA);
}
#endif
