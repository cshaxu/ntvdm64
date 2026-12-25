#include "native_text.h"
#include "compat/console/console_services_interface.h"
static LONG ntvwm_exe_limit(LONGLONG value,LONG extent){return (LONG)max(0,min(value,extent-1));}
DWORD ntvwm_exe_mouse_geometry(ntvwm_exe_mouse *m,SMALL_RECT r,DWORD height)
{
    if(!height || height>32 || r.Left<0 || r.Top<0 || r.Right<r.Left || r.Bottom<r.Top)return ERROR_INVALID_DATA;
    LONG w=(r.Right-r.Left+1)*8,h=(r.Bottom-r.Top+1)*height;
    m->x=m->ready?ntvwm_exe_limit(m->x,w):w/2;m->y=m->ready?ntvwm_exe_limit(m->y,h):h/2;
    m->viewport=r;m->font_height=height;m->ready=TRUE;
    return 0;
}
COORD ntvwm_exe_pointer_cell(const ntvwm_exe_mouse *m)
{
    if(!m->visible || !m->ready)return (COORD){-1,-1};
    return (COORD){(SHORT)(m->x/8),(SHORT)(m->y/m->font_height)};
}
DWORD ntvwm_exe_mouse_input(ntvwm_exe_mouse *m,const compat_console_frame_mouse_input *f,INPUT_RECORD *out,DWORD *n)
{
    *n=0;
    if(!m->ready || !compat_console_frame_mouse_input_valid(f))return ERROR_INVALID_DATA;
    SMALL_RECT r=m->viewport;
    BOOL wheel=f->action==COMPAT_CONSOLE_MOUSE_WHEEL;
    if(!wheel){
        m->x=ntvwm_exe_limit((LONGLONG)m->x+f->dx,8*(r.Right-r.Left+1));
        m->y=ntvwm_exe_limit((LONGLONG)m->y+f->dy,m->font_height*(r.Bottom-r.Top+1));
    }
    m->visible=f->action!=CONSOLE_MOUSE_LEAVE;
    INPUT_RECORD event={.EventType=MOUSE_EVENT,.Event.MouseEvent={
        {(SHORT)(r.Left+m->x/8),(SHORT)(r.Top+m->y/m->font_height)},m->buttons,f->control,MOUSE_MOVED}};
    if(!wheel && (f->dx || f->dy))out[(*n)++]=event;
    if(m->buttons!=f->buttons || f->action==COMPAT_CONSOLE_MOUSE_DOUBLE){
        event.Event.MouseEvent.dwEventFlags=f->action==COMPAT_CONSOLE_MOUSE_DOUBLE?DOUBLE_CLICK:0;
        event.Event.MouseEvent.dwButtonState=m->buttons=f->buttons;
        out[(*n)++]=event;
    }
    if(wheel){
        event.Event.MouseEvent.dwEventFlags=f->dx?MOUSE_HWHEELED:MOUSE_WHEELED;
        event.Event.MouseEvent.dwButtonState|=(DWORD)(f->dx?f->dx:f->dy)<<16;
        out[(*n)++]=event;
    }
    return 0;
}
void ntvwm_exe_mouse_compose(COORD p,const compat_console_video_description *d,BYTE *pixels)
{
    if((DWORD)p.X<d->width && (DWORD)p.Y<d->height)
        pixels[sizeof(compat_console_text_style)+p.Y*d->stride+p.X*(d->stride/d->width)+1]^=0x77;
}
DWORD ntvwm_exe_frame_bounds(const CONSOLE_SCREEN_BUFFER_INFOEX *s,const CONSOLE_CURSOR_INFO *k,DWORD n,const compat_console_text_style *f)
{
    SMALL_RECT r=s->srWindow;
    if(!k->dwSize || k->dwSize>100 || f->attribute_font_select>1 || !f->font_height || f->font_height>32 ||
       r.Left<0 || r.Top<0 || r.Right<r.Left || r.Bottom<r.Top || r.Right>=s->dwSize.X || r.Bottom>=s->dwSize.Y ||
       n!=(DWORD)s->dwSize.X*s->dwSize.Y)return ERROR_INVALID_DATA;
    return r.Right-r.Left>=160 || r.Bottom-r.Top>=96 ? ERROR_NOT_SUPPORTED : 0;
}
static BYTE ntvwm_exe_glyph(const CHAR_INFO *cell,int x)
{
    static const WCHAR symbols[]=L"\x263a\x263b\x2665\x2666\x2663\x2660\x2022\x25d8\x25cb\x25d9\x2642\x2640\x266a\x266b\x263c\x25ba\x25c4\x2195\x203c\xb6\xa7\x25ac\x21a8\x2191\x2193\x2192\x2190\x221f\x2194\x25b2\x25bc";
    WCHAR ch=cell->Char.UnicodeChar;
    if((cell->Attributes&COMMON_LVB_TRAILING_BYTE) || (x && IS_LOW_SURROGATE(ch) && IS_HIGH_SURROGATE(cell[-1].Char.UnicodeChar)))return ' ';
    if(!ch)return ' ';
    if(ch<32 || ch==127 || IS_LOW_SURROGATE(ch) || IS_HIGH_SURROGATE(ch))return '?';
    if(ch<127)return (BYTE)ch;
    if(ch==0x2302)return 127;
    const WCHAR *p=wcschr(symbols,ch);
    if(p)return (BYTE)(1+p-symbols);
    char b;
    return WideCharToMultiByte(437,WC_NO_BEST_FIT_CHARS,&ch,1,&b,1,"?",NULL)==1?(BYTE)b:'?';
}
DWORD ntvwm_exe_text_frame_pack(const CONSOLE_SCREEN_BUFFER_INFOEX *s,const CONSOLE_CURSOR_INFO *k,const CHAR_INFO *page,DWORD n,
    const compat_console_text_style *font,compat_console_video_description *d,BYTE **out)
{
    DWORD e=ntvwm_exe_frame_bounds(s,k,n,font);if(e)return e;
    SMALL_RECT r=s->srWindow;
    DWORD w=r.Right-r.Left+1,h=r.Bottom-r.Top+1,bpp=2;
    for(int y=r.Top;y<=r.Bottom && bpp==2;y++)
        for(int x=r.Left;x<=r.Right;x++)if(page[y*s->dwSize.X+x].Attributes&COMMON_LVB_UNDERSCORE){bpp=3;break;}
    *d=(compat_console_video_description){.width=w,.height=h,.stride=w*bpp,.bytes=sizeof(*font)+w*h*bpp,.kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME};
    compat_console_encode_palette(d->palette,s->ColorTable);
    *out=HeapAlloc(GetProcessHeap(),0,d->bytes);
    if(!*out)return ERROR_NOT_ENOUGH_MEMORY;
    compat_console_text_style *f=(compat_console_text_style *)*out;
    *f=*font;f->cursor_column=s->dwCursorPosition.X-r.Left;f->cursor_row=s->dwCursorPosition.Y-r.Top;
    f->cursor_visible=k->bVisible && (DWORD)f->cursor_column<w && (DWORD)f->cursor_row<h;
    f->cursor_height=(f->font_height*k->dwSize+99)/100;f->cursor_start=f->font_height-f->cursor_height;
    f->cursor_start1=f->cursor_height1=0;
    BYTE *dst=(BYTE *)(f+1);
    for(int y=r.Top;y<=r.Bottom;y++)for(int x=r.Left;x<=r.Right;x++){
        const CHAR_INFO *cell=page+y*s->dwSize.X+x;
        WORD a=cell->Attributes;
        *dst++=ntvwm_exe_glyph(cell,x);
        *dst++=(BYTE)((a&COMMON_LVB_REVERSE_VIDEO)?(a<<4)|((a>>4)&15):a);
        if(bpp==3)*dst++=(a&COMMON_LVB_UNDERSCORE)?COMPAT_CONSOLE_TEXT_UNDERLINE:0;
    }
    return 0;
}
