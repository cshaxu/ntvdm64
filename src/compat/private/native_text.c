#include "compat/include/native_console_text_frame.h"
#include <wchar.h>
static LONG clamp(LONGLONG x,LONG limit){return (LONG)max(0,min(x,limit-1));}
DWORD ntvwm_mouse_geometry(ntvwm_mouse *m,SMALL_RECT rect,DWORD h)
{
    if(!m || !h || h>32 || rect.Left<0 || rect.Top<0 || rect.Right<rect.Left || rect.Bottom<rect.Top)return ERROR_INVALID_DATA;
    LONG w=(rect.Right-rect.Left+1)*8,rows=(rect.Bottom-rect.Top+1)*h;
    m->x=m->ready?clamp(m->x,w):w/2;m->y=m->ready?clamp(m->y,rows):rows/2;
    m->ready=TRUE;m->viewport=rect;m->font_height=h;return 0;
}
DWORD ntvwm_mouse_input(ntvwm_mouse *m,const console_frame_mouse_input *f,INPUT_RECORD *events,DWORD *n)
{
    *n=0;
    if(!m->ready || !console_frame_mouse_input_valid(f))return ERROR_INVALID_DATA;
    LONG w=(m->viewport.Right-m->viewport.Left+1)*8,h=(m->viewport.Bottom-m->viewport.Top+1)*m->font_height;
    m->visible=f->action!=CONSOLE_MOUSE_LEAVE;
    m->x=clamp((LONGLONG)m->x+f->dx,w);m->y=clamp((LONGLONG)m->y+f->dy,h);
    INPUT_RECORD r={MOUSE_EVENT};
    r.Event.MouseEvent=(MOUSE_EVENT_RECORD){{(SHORT)(m->viewport.Left+m->x/8),(SHORT)(m->viewport.Top+m->y/m->font_height)},m->buttons,f->control,MOUSE_MOVED};
    if(f->dx || f->dy)events[(*n)++]=r;
    if(m->buttons!=f->buttons){
        r.Event.MouseEvent.dwEventFlags=0;
        r.Event.MouseEvent.dwButtonState=m->buttons=f->buttons;
        events[(*n)++]=r;
    }
    return 0;
}
void ntvwm_mouse_compose(const ntvwm_mouse *m,const console_video_description *d,BYTE *payload)
{
    if(!m->ready || !m->visible || !d->width)return;
    DWORD x=m->x/8,y=m->y/m->font_height;
    if(x<d->width && y<d->height)payload[sizeof(console_text_style)+y*d->stride+x*(d->stride/d->width)+1]^=0x77;
}
static BYTE glyph(const CHAR_INFO *p,BOOL previous)
{
    WCHAR x=p->Char.UnicodeChar;
    if((p->Attributes&COMMON_LVB_TRAILING_BYTE) || (IS_LOW_SURROGATE(x)&&previous&&IS_HIGH_SURROGATE(p[-1].Char.UnicodeChar)))return ' ';
    if(!x)return ' ';
    if(x<32 || x==127)return '?';
    if(x<128)return (BYTE)x;
    if(x==0x2302)return 127;
    static const WCHAR low[]=L"\0\u263a\u263b\u2665\u2666\u2663\u2660\u2022\u25d8\u25cb\u25d9\u2642\u2640\u266a\u266b\u263c\u25ba\u25c4\u2195\u203c\u00b6\u00a7\u25ac\u21a8\u2191\u2193\u2192\u2190\u221f\u2194\u25b2\u25bc";
    const WCHAR *found=wcschr(low+1,x);if(found)return (BYTE)(found-low);
    char b;return !IS_HIGH_SURROGATE(x) && !IS_LOW_SURROGATE(x) &&
        WideCharToMultiByte(437,WC_NO_BEST_FIT_CHARS,&x,1,&b,1,"?",NULL)?(BYTE)b:'?';
}
DWORD ntvwm_text_frame_pack(const CONSOLE_SCREEN_BUFFER_INFOEX *s,const CONSOLE_CURSOR_INFO *cursor,
    const CHAR_INFO *cells,DWORD total,const console_text_style *font,console_video_description *d,BYTE **result)
{
    if(!d || !result)return ERROR_INVALID_PARAMETER;
    *result=NULL;*d=(console_video_description){0};
    if(!s || !cursor || !cells || !font)return ERROR_INVALID_PARAMETER;
    SMALL_RECT r=s->srWindow;
    if(!cursor->dwSize || cursor->dwSize>100 || font->attribute_font_select>1 ||
       !font->font_height || font->font_height>32 || r.Left<0 || r.Top<0 || r.Right<r.Left || r.Bottom<r.Top ||
       r.Right>=s->dwSize.X || r.Bottom>=s->dwSize.Y || total!=(DWORD)s->dwSize.X*s->dwSize.Y)return ERROR_INVALID_DATA;
    if(r.Right-r.Left>=160 || r.Bottom-r.Top>=96)return ERROR_NOT_SUPPORTED;
    DWORD stride=2;
    for(int y=r.Top;y<=r.Bottom;y++)for(int x=r.Left;x<=r.Right;x++)
        if(cells[y*s->dwSize.X+x].Attributes&COMMON_LVB_UNDERSCORE)stride=3;
    *d=(console_video_description){.kind=CONSOLE_VIDEO_TEXT_FRAME,.width=r.Right-r.Left+1,.height=r.Bottom-r.Top+1};
    d->stride=d->width*stride;d->bytes=sizeof(*font)+d->height*d->stride;
    for(int i=0;i<16;i++){COLORREF c=s->ColorTable[i];d->palette[i]=RGB(GetBValue(c),GetGValue(c),GetRValue(c));}
    console_text_style *style=HeapAlloc(GetProcessHeap(),0,d->bytes);if(!style)return ERROR_OUTOFMEMORY;
    *style=*font;style->cursor_column=s->dwCursorPosition.X-r.Left;style->cursor_row=s->dwCursorPosition.Y-r.Top;
    style->cursor_visible=!!cursor->bVisible;style->cursor_height=(cursor->dwSize*style->font_height+99)/100;
    style->cursor_start=style->font_height-style->cursor_height;style->cursor_height1=style->cursor_start1=0;
    BYTE *data=(BYTE *)(style+1);
    for(int y=r.Top;y<=r.Bottom;y++)for(int x=r.Left;x<=r.Right;x++){
        const CHAR_INFO *p=&cells[y*s->dwSize.X+x];WORD a=p->Attributes;
        *data++=glyph(p,x>0);*data++=(BYTE)((a&COMMON_LVB_REVERSE_VIDEO)?((a&15)<<4)|((a&240)>>4):a);
        if(stride==3)*data++=(a&COMMON_LVB_UNDERSCORE)?CONSOLE_TEXT_UNDERLINE:0;
    }
    *result=(BYTE *)style;return 0;
}
