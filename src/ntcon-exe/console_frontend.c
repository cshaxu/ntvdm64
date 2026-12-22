#include "console_frontend.h"
#include <limits.h>

C_ASSERT(sizeof(CHAR_INFO)==sizeof(console_io_cell) &&
    offsetof(CHAR_INFO,Attributes)==offsetof(console_io_cell,attribute));

static BOOL valid_request(const console_io_request *q)
{
    const console_io_state *s=&q->state;
    DWORD n=q->bytes,op=q->operation;
    if(n>CONSOLE_IO_MAX_DATA_BYTES || (n && !q->data) || s->input>1 || s->cursor_visible>1 ||
       s->has_clip>1 || s->attribute>USHRT_MAX || s->character>UCHAR_MAX)return FALSE;
    if(op<CONSOLE_IO_GET_POINTER && op!=CONSOLE_IO_WINDOW_QUERY) {
        int32_t coords[]={s->x,s->y,s->width,s->height,s->left,s->right,s->top,s->bottom,
            s->clip_left,s->clip_right,s->clip_top,s->clip_bottom};
        for(size_t i=0;i<ARRAYSIZE(coords);i++)if(coords[i]!=(SHORT)coords[i])return FALSE;
    }
    switch(op) {
    case CONSOLE_IO_WRITE:return TRUE;
    case CONSOLE_IO_GET_TITLE_A:return !n && s->count<=CONSOLE_IO_TILE_BYTES;
    case CONSOLE_IO_PUBLISH_TITLE_A:
        if(n>CONSOLE_IO_TITLE_BYTES)return FALSE;
        /* fall through */
    case CONSOLE_IO_SET_TITLE_A:return n && memchr(q->data,0,n)==q->data+n-1;
    case CONSOLE_IO_VIDEO_BEGIN:return n==sizeof(console_video_description);
    case CONSOLE_IO_VIDEO_DATA:return n>0;
    case CONSOLE_IO_PREPEND_KEYS:return s->count<=CONSOLE_IO_INPUT_CAPACITY && n==sizeof(console_io_input)*s->count;
    case CONSOLE_IO_READ_INPUT:case CONSOLE_IO_PEEK_INPUT:
        return s->count<=CONSOLE_IO_INPUT_CAPACITY && s->mode<=CONSOLE_IO_INPUT_RETURNABLE &&
            (!n || (op==CONSOLE_IO_READ_INPUT && s->mode && n%8==0 && n/8<=CONSOLE_IO_INPUT_LIVE_CAPACITY));
    case CONSOLE_IO_PRESENT_BARRIER:return !n && s->mode;
    case CONSOLE_IO_WINDOW_MODAL:return !n && s->mode<=1 && s->count;
    case CONSOLE_IO_CURRENT_FONT:case CONSOLE_IO_WINDOW_RECT:return !n && s->mode<=1;
    case CONSOLE_IO_PREPARE_TEXT_REGION:return !n && s->width>0 && s->height>0 &&
        s->width<=SHRT_MAX && s->height<=SHRT_MAX;
    case CONSOLE_IO_READ_CELLS_A:case CONSOLE_IO_READ_CELLS_W:
    case CONSOLE_IO_WRITE_CELLS_A:case CONSOLE_IO_WRITE_CELLS_W: {
        size_t bytes=(size_t)s->width*s->height*sizeof(CHAR_INFO);
        return s->width>0 && s->height>0 && bytes<=CONSOLE_IO_TILE_BYTES &&
            n==(op>=CONSOLE_IO_WRITE_CELLS_A ? bytes : 0);
    }
    default:return !n;
    }
}

static DWORD input_batch(frontend_console *c,const console_io_request *q,console_io_reply *r)
{
    INPUT_RECORD batch[CONSOLE_IO_INPUT_CAPACITY]={0};
    uint64_t tags[CONSOLE_IO_INPUT_CAPACITY]={0};
    BOOL prepend=q->operation==CONSOLE_IO_PREPEND_KEYS;
    DWORD count=0;
    if(prepend)for(DWORD i=0;i<q->state.count;i++) {
        console_io_input key;
        memcpy(&key,q->data+i*sizeof(key),sizeof(key));
        if(key.type!=KEY_EVENT || !console_decode_key(&key,&batch[i].Event.KeyEvent))return ERROR_INVALID_DATA;
        batch[i].EventType=KEY_EVENT;
        tags[i]=((uint64_t)key.receipt_high<<32)+key.receipt_low;
    }
    DWORD error=frontend_channel_input(c,q,batch,tags,&count);
    if(error)return error;
    if(!prepend)for(DWORD i=0;i<count;i++) {
        const INPUT_RECORD *p=batch+i;
        const MOUSE_EVENT_RECORD *m=&p->Event.MouseEvent;
        console_io_input w={.type=p->EventType};
        switch(p->EventType) {
        case KEY_EVENT:w=console_encode_key(&p->Event.KeyEvent);break;
        case MOUSE_EVENT:
            w.x=m->dwMousePosition.X;w.y=m->dwMousePosition.Y;
            w.buttons=m->dwButtonState;w.control=m->dwControlKeyState;w.flags=m->dwEventFlags;
            break;
        case CONSOLE_INPUT_FRAME_MOUSE: {
            console_frame_mouse_input frame;
            memcpy(&frame,&p->Event,sizeof(frame));
            if(!console_frame_mouse_input_valid(&frame))return ERROR_INVALID_DATA;
            w.x=frame.dx;w.y=frame.dy;w.buttons=frame.buttons;w.control=frame.control;
            w.flags=frame.action;w.menu=frame.width;w.focus=frame.height;
            break;
        }
        case WINDOW_BUFFER_SIZE_EVENT:
            w.x=p->Event.WindowBufferSizeEvent.dwSize.X;w.y=p->Event.WindowBufferSizeEvent.dwSize.Y;
            break;
        case MENU_EVENT:w.menu=p->Event.MenuEvent.dwCommandId;break;
        case FOCUS_EVENT:w.focus=!!p->Event.FocusEvent.bSetFocus;break;
        default:return ERROR_INVALID_DATA;
        }
        w.receipt_low=(uint32_t)tags[i];w.receipt_high=(uint32_t)(tags[i]>>32);
        memcpy(r->data+i*sizeof(w),&w,sizeof(w));
    }
    r->state.count=count;
    if(!prepend)r->bytes=count*sizeof(console_io_input);
    return 0;
}

// A false Win32 result and a zero last-error are distinct wire fields.
static DWORD native_failure(console_io_reply *r)
{
    r->result=FALSE;
    return GetLastError();
}

static DWORD console_operation(frontend_console *c,const console_io_request *q,console_io_reply *r)
{
    const console_io_state *s=&q->state;
    console_io_state *a=&r->state;
    HANDLE out=c->output,mode_handle=s->input ? c->input : out;
    SMALL_RECT *view=c->logical_window,box={(SHORT)s->left,(SHORT)s->top,(SHORT)s->right,(SHORT)s->bottom};
    COORD at={(SHORT)s->x,(SHORT)s->y},size={(SHORT)s->width,(SHORT)s->height},zero={0};
    CONSOLE_SCREEN_BUFFER_INFO b;
    CONSOLE_CURSOR_INFO cursor={s->cursor_size,s->cursor_visible};
    CONSOLE_FONT_INFO font;
    DWORD n=0;
    POINT point={s->x,s->y};
    RECT rect={s->left,s->top,s->right,s->bottom};
    BOOL ok;
    SetLastError(0);
    switch(q->operation) {
    case CONSOLE_IO_BARRIER:case CONSOLE_IO_PRESENT_BARRIER:return 0;
    case CONSOLE_IO_PREPEND_KEYS:case CONSOLE_IO_READ_INPUT:case CONSOLE_IO_PEEK_INPUT:return input_batch(c,q,r);
    case CONSOLE_IO_GET_MODE:
        if(!GetConsoleMode(mode_handle,&n))return native_failure(r);
        a->mode=n;return 0;
    case CONSOLE_IO_SET_MODE:ok=SetConsoleMode(mode_handle,s->mode);break;
    case CONSOLE_IO_WRITE:ok=WriteConsoleA(out,q->data,q->bytes,&n,NULL);break;
    case CONSOLE_IO_FILL_CHARACTER:ok=FillConsoleOutputCharacterA(out,(CHAR)s->character,s->count,at,&n);break;
    case CONSOLE_IO_FILL_ATTRIBUTE:ok=FillConsoleOutputAttribute(out,(WORD)s->attribute,s->count,at,&n);break;
    case CONSOLE_IO_CURSOR_POSITION:ok=SetConsoleCursorPosition(out,at);break;
    case CONSOLE_IO_CURSOR_INFO:ok=SetConsoleCursorInfo(out,&cursor);break;
    case CONSOLE_IO_GET_CURSOR_INFO:
        if(!GetConsoleCursorInfo(out,&cursor))return native_failure(r);
        a->cursor_size=cursor.dwSize;a->cursor_visible=!!cursor.bVisible;return 0;
    case CONSOLE_IO_ATTRIBUTE:
        ok=GetConsoleScreenBufferInfo(out,&b) && (b.wAttributes==s->attribute || SetConsoleTextAttribute(out,(WORD)s->attribute));
        break;
    case CONSOLE_IO_SCROLL: {
        SMALL_RECT clip={(SHORT)s->clip_left,(SHORT)s->clip_top,(SHORT)s->clip_right,(SHORT)s->clip_bottom};
        CHAR_INFO fill={0};
        fill.Char.AsciiChar=(CHAR)s->character;fill.Attributes=(WORD)s->attribute;
        ok=ScrollConsoleScreenBufferA(out,&box,s->has_clip ? &clip : NULL,at,&fill);
        break;
    }
    case CONSOLE_IO_SCREEN_INFO:
        if(!GetConsoleScreenBufferInfo(out,&b))return native_failure(r);
        a->x=b.dwCursorPosition.X;a->y=b.dwCursorPosition.Y;a->attribute=b.wAttributes;
        a->width=b.dwSize.X;a->height=b.dwSize.Y;
        a->max_width=view ? 160 : b.dwMaximumWindowSize.X;
        a->max_height=view ? 96 : b.dwMaximumWindowSize.Y;
        box=view ? *view : b.srWindow;
        ok=TRUE;goto cells;
    case CONSOLE_IO_READ_CELLS_A:case CONSOLE_IO_READ_CELLS_W:
    case CONSOLE_IO_WRITE_CELLS_A:case CONSOLE_IO_WRITE_CELLS_W: {
        CHAR_INFO *tile=(CHAR_INFO *)r->data;
        if(q->bytes) {
            memcpy(tile,q->data,q->bytes);
            ok=(q->operation==CONSOLE_IO_WRITE_CELLS_A ? WriteConsoleOutputA : WriteConsoleOutputW)(out,tile,size,zero,&box);
        } else {
            ok=(q->operation==CONSOLE_IO_READ_CELLS_A ? ReadConsoleOutputA : ReadConsoleOutputW)(out,tile,size,zero,&box);
            if(ok)r->bytes=size.X*size.Y*sizeof(*tile);
        }
    }
cells:
        a->left=box.Left;a->top=box.Top;a->right=box.Right;a->bottom=box.Bottom;
        break;
    case CONSOLE_IO_BUFFER_SIZE:
        ok=opennt_console_resize_grid(out,&size,view ? GRID_SHRINK : GRID_ABSOLUTE,NULL);
        if(ok && view) {
            view->Right=min(size.X-1,view->Right);view->Bottom=min(size.Y-1,view->Bottom);
            view->Left=min(view->Right,view->Left);view->Top=min(view->Bottom,view->Top);
        }
        break;
    case CONSOLE_IO_WINDOW_RECT: {
        if(!view) {ok=opennt_console_resize_grid(out,NULL,s->mode ? GRID_ABSOLUTE : GRID_RELATIVE,&box);break;}
        SMALL_RECT origin=s->mode ? (SMALL_RECT){0} : *view;
        int l=s->left+origin.Left,t=s->top+origin.Top,x=s->right+origin.Right,y=s->bottom+origin.Bottom;
        if(!GetConsoleScreenBufferInfo(out,&b))return native_failure(r);
        if(l<0 || t<0 || l>x || t>y || x>=b.dwSize.X || y>=b.dwSize.Y || x-l>=160 || y-t>=96)
            return ERROR_INVALID_PARAMETER;
        *view=(SMALL_RECT){(SHORT)l,(SHORT)t,(SHORT)x,(SHORT)y};
        return 0;
    }
    case CONSOLE_IO_KEYBOARD_LAYOUT: {
        typedef BOOL (WINAPI *layout_proc)(LPSTR);
        layout_proc layout=(layout_proc)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetConsoleKeyboardLayoutNameA");
        if(!layout)return ERROR_CALL_NOT_IMPLEMENTED;
        ok=layout((char *)r->data);
        if(ok)r->bytes=KL_NAMELENGTH;
        break;
    }
    case CONSOLE_IO_GET_DISPLAY_MODE:
        if(!GetConsoleDisplayMode(&n))return native_failure(r);
        a->mode=n;return 0;
    case CONSOLE_IO_SET_DISPLAY_MODE:
        if(!SetConsoleDisplayMode(out,s->mode,&size))return native_failure(r);
        goto dimensions;
    case CONSOLE_IO_CURRENT_FONT:
        if(!GetCurrentConsoleFont(out,s->mode,&font))return native_failure(r);
        a->count=font.nFont;size=font.dwFontSize;goto dimensions;
    case CONSOLE_IO_FONT_SIZE:
        size=GetConsoleFontSize(out,s->count);
        if(!size.X && !size.Y)return native_failure(r);
dimensions:
        a->x=size.X;a->y=size.Y;return 0;
    case CONSOLE_IO_CODE_PAGE:
        n=s->input ? GetConsoleCP() : GetConsoleOutputCP();
        ok=n!=0;break;
    case CONSOLE_IO_GET_TITLE_A:
        memset(r->data,0x55,s->count);
        a->count=GetConsoleTitleA((char *)r->data,s->count);
        if(s->count && (a->count || !r->data[0]))r->bytes=min(s->count,a->count+1);
        return a->count ? 0 : GetLastError();
    case CONSOLE_IO_SET_TITLE_A:
        if(!SetConsoleTitleA((char *)q->data))return native_failure(r);
        return frontend_channel_control(c,q,r);
    case CONSOLE_IO_GET_POINTER:
        if(!GetCursorPos(&point))return native_failure(r);
        a->x=point.x;a->y=point.y;return 0;
    case CONSOLE_IO_SET_POINTER:ok=SetCursorPos(point.x,point.y);break;
    case CONSOLE_IO_SET_POINTER_CLIP:
        if(frontend_channel_control(c,q,r)==ERROR_BUSY)return 0;
        ok=ClipCursor(s->has_clip ? &rect : NULL);break;
    case CONSOLE_IO_GET_POINTER_CLIP:
        if(!GetClipCursor(&rect))return native_failure(r);
        goto rectangle;
    case CONSOLE_IO_WINDOW_QUERY: {
        if(s->mode==CONSOLE_WINDOW_PRESENTATION_ONLY)return 0;
        if(s->mode==CONSOLE_WINDOW_TEXT_FRAME_REQUIRED)return frontend_channel_control(c,q,r);
        HWND hwnd=GetConsoleWindow();
        if(!hwnd)return ERROR_CALL_NOT_IMPLEMENTED;
        switch(s->mode) {
        case CONSOLE_WINDOW_ICONIC:a->left=IsIconic(hwnd);return 0;
        case CONSOLE_WINDOW_CLIENT_TO_SCREEN:
            if(!ClientToScreen(hwnd,&point))return native_failure(r);
            a->left=point.x;a->top=point.y;return 0;
        case CONSOLE_WINDOW_CLIENT_RECT:
            if(!GetClientRect(hwnd,&rect))return native_failure(r);
            break;
        default:return ERROR_CALL_NOT_IMPLEMENTED;
        }
    }
rectangle:
        a->left=rect.left;a->top=rect.top;a->right=rect.right;a->bottom=rect.bottom;
        return 0;
    case CONSOLE_IO_VIDEO_BEGIN: {
        console_video_description frame;
        memcpy(&frame,q->data,sizeof(frame));
        return frontend_video_begin(&c->video,s->mode,&frame);
    }
    case CONSOLE_IO_VIDEO_TEXT:return frontend_video_text(&c->video,s->mode);
    default:return frontend_channel_control(c,q,r);
    }
    a->count=n;
    return ok ? 0 : native_failure(r);
}

DWORD frontend_console_dispatch(frontend_console *c,const console_io_request *q,console_io_reply *r)
{
    if(!c || !q || !r)return ERROR_INVALID_PARAMETER;
    *r=(console_io_reply){.data=r->data};
    if(!valid_request(q))return ERROR_INVALID_DATA;
    DWORD op=q->operation;
    BOOL screen=(op>=CONSOLE_IO_WRITE && op<=CONSOLE_IO_ATTRIBUTE) ||
        (op>=CONSOLE_IO_READ_CELLS_A && op<=CONSOLE_IO_WINDOW_RECT) || op==CONSOLE_IO_GET_CURSOR_INFO;
    BOOL write=screen && op!=CONSOLE_IO_GET_CURSOR_INFO && op!=CONSOLE_IO_SCREEN_INFO &&
        op!=CONSOLE_IO_READ_CELLS_A && op!=CONSOLE_IO_READ_CELLS_W;
    r->error=frontend_channel_enter(c,screen);
    if(!r->error) {
        r->result=TRUE;
        r->error=console_operation(c,q,r);
        DWORD end=frontend_channel_leave(c,screen,write);
        if(!r->error && r->result)r->error=end;
    }
    if(r->error)r->result=FALSE;
    return 0;
}
