#include "window_frame.h"

/* display.c validates the complete payload before publication. Decode only
 * that immutable snapshot into the current, unheld KVM writer. */
DWORD frontend_window_decode_frame(const frontend_video *v,kvm_window_frame_storage *out)
{
    if(!v || !out) return ERROR_INVALID_PARAMETER;
    if(!v->published_serial || !v->pixels) return ERROR_NO_DATA;
    const console_video_description *d=&v->description;
    unsigned w=d->width,h=d->height;
    BOOL text=d->kind==CONSOLE_VIDEO_TEXT_FRAME;
    if(!text && d->kind!=CONSOLE_VIDEO_DIB) return ERROR_INVALID_DATA;
    lib_status status=text ? kvm_window_frame_prepare_text(out,w,h,w,LIB_TRUE) :
        kvm_window_frame_prepare_graphics(out,w,h,w);
    if(status==LIB_STATUS_NO_MEMORY) return ERROR_NOT_ENOUGH_MEMORY;
    if(status!=LIB_STATUS_OK) return ERROR_INVALID_DATA;
    if(text) {
        const console_text_style *s=(const void *)v->pixels;
        const BYTE *cell=v->pixels+sizeof *s;
        unsigned step=d->stride/w;
        kvm_text_frame *t=out->data.text;
        memcpy(t->font->primary,s->fonts[0],sizeof t->font->primary);
        memcpy(t->font->secondary,s->fonts[1],sizeof t->font->secondary);
        memcpy(t->text_palette,d->palette,sizeof t->text_palette);
        t->font_height=s->font_height;
        t->underline_row=s->font_height-1;
        t->cursor_mode=s->cursor_visible ? KVM_CURSOR_HOST : KVM_CURSOR_DISABLED;
        t->cursor_phase=LIB_TRUE;
        t->cursor_column=s->cursor_column;
        t->cursor_row=s->cursor_row;
        t->cursor[0]=(kvm_text_cursor_span){(lib_u32)s->cursor_start,(lib_u32)s->cursor_height};
        t->cursor[1]=(kvm_text_cursor_span){(lib_u32)s->cursor_start1,(lib_u32)s->cursor_height1};
        for(unsigned i=0;i<w*h;i++,cell+=step) {
            BYTE a=cell[1];
            unsigned bank=s->attribute_font_select && (a&8);
            unsigned underline=step==3 && (cell[2]&CONSOLE_TEXT_UNDERLINE);
            t->cells[i]=kvm_text_glyph(*cell+256*bank,a|(underline<<8));
        }
        if(kvm_window_frame_validate(&out->frame)!=LIB_STATUS_OK) return ERROR_INVALID_DATA;
    } else {
        lib_u32 *pixel=out->data.graphics->pixels;
        for(unsigned y=0;y<h;y++) {
            const BYTE *row=v->pixels+(SIZE_T)y*d->stride;
            for(unsigned x=0;x<w;x++) {
                unsigned index=d->depth==8 ? row[x] : !!(row[x>>3]&(128u>>(x&7)));
                *pixel++=d->palette[index];
            }
        }
    }
    out->frame.sequence=v->published_serial;
    return 0;
}
