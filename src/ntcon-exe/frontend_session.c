#include "frontend_session.h"
#include "console_frontend.h"
#include "window_controller.h"
#include "window_keyboard.h"
#include "window_mouse.h"
#include "window_frame.h"
#include "common/protocol/frontend_lifecycle.h"
#include "lib-nxvm/lib/kvm-window/render.h"
#include "compat/include/console_grid.h"
#include <stdint.h>

/* Local queue metadata is never part of the worker wire format. A zero
 * source marks input returned by a worker or synthesized independently of a
 * physical source; it must not be mistaken for a Console/Window receipt. */
typedef struct frontend_input_item {
    INPUT_RECORD record;
    uint64_t source;
    uint64_t receipt;
    BOOL retirement;
} frontend_input_item;
typedef struct frontend_input_transition {
    KEY_EVENT_RECORD key;
    uint64_t receipt;
    BOOL removed;
} frontend_input_transition;
typedef struct frontend_input_owner {
    const void *owner;
    uint64_t source;
    BOOL retired,defer,returnable;
    frontend_window_keyboard_state keys;
    frontend_window_keyboard_state baseline;
    frontend_input_transition *history;
    DWORD history_count,history_capacity;
    struct frontend_input_owner *next;
} frontend_input_owner;

/* Visible presentation and copied input only. The active identity is a local
 * authenticated channel, never a worker kind, process tree or task record. */
struct frontend_session {
    CRITICAL_SECTION io_lock,handoff_lock;
    DWORD original_input_mode;
    BOOL input_mode_saved;
    DWORD parked_input_mode;
    BOOL parked;
    /* Management Console-close has returned the borrowed Console.  This is
     * terminal presentation state: late video/display requests must not make
     * CAF visible again after NTSRV observes the acknowledgement. */
    BOOL console_return_frozen;
    HANDLE stop,refresh,refreshed,thread,changed,video_committed,park,park_done,return_console,
        return_done,control[2];
    DWORD park_error;
    DWORD return_error;
    HANDLE console_input,console_output,console_surface,logical_surface;
    SMALL_RECT logical_window;
    COORD attempted_canvas;
    /* Root teardown returns the canonical buffer without undoing the DOS
     * worker's final cell grid, viewport, or cursor position. */
    CONSOLE_CURSOR_INFO original_cursor;
    BOOL original_cursor_saved;
    uint32_t original_palette[16];
    BOOL original_palette_saved;
    HANDLE handoff,handoff_done;
    const void *handoff_owner;
    BOOL handoff_active;
    DWORD handoff_error;
    const void *owner;
    const void *title_owner;
    char worker_title[CONSOLE_IO_TITLE_BYTES];
    BOOL worker_title_valid;
    char handoff_title[CONSOLE_IO_TITLE_BYTES];
    BOOL handoff_title_valid;
    uint32_t title_epoch;
    const frontend_video *video;
    uint32_t video_serial;
    /* Only the presentation thread advances this frontier after it has handed
     * the immutable frame to the Window renderer. It is never a producer-side
     * receipt or a logical Console publication acknowledgement. */
    const frontend_video *committed_video;
    uint32_t committed_video_serial;
    console_text_configuration text_configuration;
    uint32_t text_revision;
    frontend_window_controller *window;
    frontend_keyboard_delivery keyboard;
    frontend_window_mouse window_mouse;
    BOOL window_active;
    BOOL console_f_down,console_shortcut;
    frontend_input_item *input;
    DWORD input_count,input_capacity;
    uint64_t input_source;
    uint64_t input_receipt;
    frontend_input_owner *input_owners;
    HANDLE input_ready;
    volatile LONG display_request;
};
/* Win32's process-wide callback has no context argument. This single binding
 * belongs only to the root frontend; the lock joins callbacks before teardown.
 * Never wait for IPC or manipulate execution from the OS callback thread. */
static SRWLOCK control_lock=SRWLOCK_INIT;
static frontend_session *control_owner;
static DWORD apply_binding(frontend_session *,const void *,BOOL);
static DWORD collect_console(frontend_session *);
static DWORD refresh_window_title(frontend_session *frontend)
{
    char title[CONSOLE_IO_TITLE_BYTES]={0};
    DWORD length;
    const void *active=frontend->owner;
    if(active && frontend->worker_title_valid && frontend->title_owner==active)
        return frontend_window_set_title(frontend->window,frontend->worker_title);
    SetLastError(ERROR_SUCCESS);
    length=GetConsoleTitleA(title,sizeof(title));
    /* A disappearing root Console is handled by the existing lifetime path;
     * a cosmetic title read must not block a pending worker handoff. */
    if(!length && GetLastError()!=ERROR_SUCCESS)return ERROR_SUCCESS;
    /* Preserve the ACP producer boundary independently of the library's
     * UTF-8 control capacity. Terminate longer host titles as before. */
    title[sizeof(title)-1]=0;
    return frontend_window_set_title(frontend->window,title);
}
static DWORD restore_cursor_shape(frontend_session *frontend)
{
    if(!frontend)return ERROR_INVALID_PARAMETER;
    if(frontend->original_cursor_saved &&
        !SetConsoleCursorInfo(frontend->console_output,&frontend->original_cursor))return GetLastError();
    return ERROR_SUCCESS;
}
/* Palette state belongs to a Console buffer, just like its cells and cursor.
 * Keep it with the copied logical surface; frame consumers only ever see the
 * already committed surface. */
static DWORD console_palette(HANDLE surface,uint32_t colours[16])
{
    CONSOLE_SCREEN_BUFFER_INFOEX info={sizeof(info)};
    DWORD index;
    if(!surface || surface==INVALID_HANDLE_VALUE || !colours)return ERROR_INVALID_PARAMETER;
    if(!GetConsoleScreenBufferInfoEx(surface,&info))return GetLastError();
    /* Console ColorTable entries are COLORREF (0x00BBGGRR), whereas the
     * frontend wire contract is 0x00RRGGBB. Keep that conversion at the
     * sole Console boundary, never in a worker or frame consumer. */
    for(index=0;index<16;++index)
        colours[index]=((DWORD)GetRValue(info.ColorTable[index])<<16)|
            ((DWORD)GetGValue(info.ColorTable[index])<<8)|GetBValue(info.ColorTable[index]);
    return ERROR_SUCCESS;
}
static DWORD console_set_palette(HANDLE surface,const uint32_t colours[16])
{
    CONSOLE_SCREEN_BUFFER_INFOEX info={sizeof(info)};
    DWORD table[16],index;
    if(!surface || surface==INVALID_HANDLE_VALUE || !colours)return ERROR_INVALID_PARAMETER;
    if(!GetConsoleScreenBufferInfoEx(surface,&info))return GetLastError();
    for(index=0;index<16;++index)
        table[index]=RGB((colours[index]>>16)&0xff,(colours[index]>>8)&0xff,colours[index]&0xff);
    if(!memcmp(info.ColorTable,table,sizeof(info.ColorTable)))return ERROR_SUCCESS;
    memcpy(info.ColorTable,table,sizeof(info.ColorTable));
    /* InfoEx returns inclusive bounds but its setter consumes exclusive
     * right/bottom. A palette-only update must not shrink the viewport. */
    ++info.srWindow.Right;++info.srWindow.Bottom;
    return SetConsoleScreenBufferInfoEx(surface,&info) ? ERROR_SUCCESS : GetLastError();
}
static DWORD restore_console_palette(frontend_session *frontend)
{
    if(!frontend)return ERROR_INVALID_PARAMETER;
    return frontend->original_palette_saved ?
        console_set_palette(frontend->console_output,frontend->original_palette) : ERROR_SUCCESS;
}
static void retain_first_error(DWORD *first,DWORD error)
{
    if(!*first && error)*first=error;
}
/* Attempt every independently reversible borrowed-Console restoration.  The
 * first failure remains the operation result, but a palette or window error
 * must never suppress restoration of the caller's cooked input mode. */
static DWORD restore_borrowed_console(frontend_session *frontend,BOOL clear_window)
{
    DWORD error=ERROR_SUCCESS;
    if(clear_window)retain_first_error(&error,frontend_window_clear(frontend->window));
    retain_first_error(&error,frontend_window_select(frontend->window,FRONTEND_DISPLAY_CONSOLE));
    if(frontend->input_mode_saved &&
        !SetConsoleMode(frontend->console_input,frontend->original_input_mode))
        retain_first_error(&error,GetLastError());
    retain_first_error(&error,restore_console_palette(frontend));
    retain_first_error(&error,restore_cursor_shape(frontend));
    /* A stale producer request is not permitted to survive a management
     * handoff and reopen graphics on the next present-loop iteration. */
    (void)InterlockedExchange(&frontend->display_request,0);
    return error;
}
/* DOS's OpenNT Console API calls operate on an inactive buffer. In a
 * multi-tab terminal, changing the active Conhost buffer to 28 rows need not
 * change the terminal's 30-row display. Keep the physical buffer unchanged
 * and project complete logical cells and cursor after each DOS mutation. */
static DWORD copy_grid(HANDLE source,HANDLE target,SMALL_RECT source_rect,COORD target_origin)
{
    COORD origin={0,0},size;
    SMALL_RECT target_rect,actual;
    CHAR_INFO *cells;
    SIZE_T count;
    BOOL ok;
    DWORD error;
    size.X=source_rect.Right-source_rect.Left+1;
    size.Y=source_rect.Bottom-source_rect.Top+1;
    if(size.X<=0 || size.Y<=0 || (SIZE_T)size.X>1000000u/(SIZE_T)size.Y)
        return ERROR_INVALID_DATA;
    count=(SIZE_T)size.X*(SIZE_T)size.Y;
    cells=HeapAlloc(GetProcessHeap(),0,count*sizeof(*cells));
    if(!cells)return ERROR_NOT_ENOUGH_MEMORY;
    actual=source_rect;
    ok=ReadConsoleOutputW(source,cells,size,origin,&actual) &&
        actual.Left==source_rect.Left && actual.Top==source_rect.Top &&
        actual.Right==source_rect.Right && actual.Bottom==source_rect.Bottom;
    if(ok) {
        target_rect=(SMALL_RECT){target_origin.X,target_origin.Y,
            target_origin.X+size.X-1,target_origin.Y+size.Y-1};
        actual=target_rect;
        ok=WriteConsoleOutputW(target,cells,size,origin,&actual) &&
            actual.Left==target_rect.Left && actual.Top==target_rect.Top &&
            actual.Right==target_rect.Right && actual.Bottom==target_rect.Bottom;
    }
    error=ok ? ERROR_SUCCESS : GetLastError();
    if(!ok && !error)error=ERROR_INVALID_DATA;
    HeapFree(GetProcessHeap(),0,cells);
    return error;
}
/* OpenNT resizeWindow shrinks a viewport before shrinking its buffer. These
 * inactive surfaces are storage, not presentation: never enlarge their native
 * viewport to the logical frame extent (which can exceed the host maximum). */
static DWORD prepare_grid_size(HANDLE surface,COORD size)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if(!GetConsoleScreenBufferInfo(surface,&info))return GetLastError();
    if(info.srWindow.Right>=size.X || info.srWindow.Bottom>=size.Y) {
        SMALL_RECT fit={0,0,
            min(size.X,info.srWindow.Right-info.srWindow.Left+1)-1,
            min(size.Y,info.srWindow.Bottom-info.srWindow.Top+1)-1};
        if(!SetConsoleWindowInfo(surface,TRUE,&fit))return GetLastError();
    }
    if((info.dwSize.X!=size.X || info.dwSize.Y!=size.Y) &&
        !SetConsoleScreenBufferSize(surface,size))return GetLastError();
    return ERROR_SUCCESS;
}
static DWORD clone_grid(HANDLE source,HANDLE *output)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    CONSOLE_CURSOR_INFO cursor;
    uint32_t palette[16];
    HANDLE copy;
    DWORD error=ERROR_SUCCESS;
    LONG row;
    *output=NULL;
    if(!GetConsoleScreenBufferInfo(source,&info) || !GetConsoleCursorInfo(source,&cursor))
        return GetLastError();
    error=console_palette(source,palette);if(error)return error;
    copy=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
    if(copy==INVALID_HANDLE_VALUE)return GetLastError();
    error=prepare_grid_size(copy,info.dwSize);if(error)goto fail;
    for(row=0;row<info.dwSize.Y;) {
        SHORT rows=(SHORT)min(info.dwSize.Y-row,max(1,4096/info.dwSize.X));
        error=copy_grid(source,copy,(SMALL_RECT){0,(SHORT)row,info.dwSize.X-1,(SHORT)(row+rows-1)},(COORD){0,(SHORT)row});
        if(error)goto fail;
        row+=rows;
    }
    if(!SetConsoleCursorPosition(copy,info.dwCursorPosition) ||
        !SetConsoleCursorInfo(copy,&cursor) || !SetConsoleTextAttribute(copy,info.wAttributes)) {
        error=GetLastError();goto fail;
    }
    error=console_set_palette(copy,palette);if(error)goto fail;
    *output=copy;return ERROR_SUCCESS;
fail:
    CloseHandle(copy);return error;
}
DWORD frontend_session_clone_text(frontend_session *frontend,HANDLE *output,SMALL_RECT *window)
{
    DWORD error;
    if(!frontend || !output || !window)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    error=clone_grid(frontend->logical_surface,output);
    if(!error)*window=frontend->logical_window;
    return error;
}
DWORD frontend_session_commit_text(frontend_session *frontend,HANDLE surface,SMALL_RECT window)
{
    HANDLE previous=frontend->logical_surface;
    frontend->logical_surface=surface;frontend->logical_window=window;
    /* Conversion committed: no prior frame describes this new grid, even
     * when the subsequent physical projection fails. Font metadata survives. */
    frontend->video=NULL;frontend->video_serial=0;
    frontend->committed_video=NULL;frontend->committed_video_serial=0;
    CloseHandle(previous);
    return frontend_session_project_text(frontend);
}
/* A VGA text frame is a complete cell publication, not a bitmap. Decode only
 * the worker's byte glyphs into the same Console cell storage used by stream
 * operations. Font data remains presentation metadata; the indexed palette
 * is committed to this same logical Console surface. */
static DWORD prepare_text_frame(frontend_session *frontend,const frontend_video *video,
    const uint32_t palette[16],HANDLE *output)
{
    const console_text_style *style=(const console_text_style *)video->pixels;
    const BYTE *text=video->pixels+sizeof(*style);
    COORD size={(SHORT)video->description.width,(SHORT)video->description.height},origin={0,0};
    SMALL_RECT rect={0,0,size.X-1,size.Y-1};
    CONSOLE_CURSOR_INFO cursor;
    HANDLE incoming=NULL;
    CHAR_INFO *cells;
    DWORD error,index,code_page,count=(DWORD)size.X*size.Y,step=video->description.stride/size.X;
    *output=NULL;
    error=clone_grid(frontend->logical_surface,&incoming);if(error)return error;
    cells=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,count*sizeof(*cells));
    if(!cells){CloseHandle(incoming);return ERROR_NOT_ENOUGH_MEMORY;}
    /* One copied frame uses one current Console code page; query anew for
     * the next frame, not once per glyph and not a persistent cache. */
    code_page=GetConsoleOutputCP();
    for(index=0;index<count;++index) {
        char glyph=(char)text[index*step];
        if(!MultiByteToWideChar(code_page,0,&glyph,1,&cells[index].Char.UnicodeChar,1)) {
            error=GetLastError();goto done;
        }
        cells[index].Attributes=text[index*step+1];
        if(step==3 && (text[index*step+2]&CONSOLE_TEXT_UNDERLINE))
            cells[index].Attributes|=COMMON_LVB_UNDERSCORE;
    }
    error=prepare_grid_size(incoming,size);if(error)goto done;
    if(!WriteConsoleOutputW(incoming,cells,size,origin,&rect)) {error=GetLastError();goto done;}
    cursor.dwSize=max(1,min(100,style->cursor_height*100/(int)style->font_height));
    cursor.bVisible=style->cursor_visible && style->cursor_column>=0 && style->cursor_row>=0 &&
        style->cursor_column<size.X && style->cursor_row<size.Y;
    if(!SetConsoleCursorInfo(incoming,&cursor) || (cursor.bVisible &&
        !SetConsoleCursorPosition(incoming,(COORD){(SHORT)style->cursor_column,(SHORT)style->cursor_row}))) {
        error=GetLastError();goto done;
    }
    error=console_set_palette(incoming,palette);if(error)goto done;
    *output=incoming;error=ERROR_SUCCESS;
    incoming=NULL;
done:
    HeapFree(GetProcessHeap(),0,cells);if(incoming)CloseHandle(incoming);return error;
}
static DWORD prepare_logical_surface(frontend_session *frontend,COORD requested,BOOL *committed)
{
    CONSOLE_SCREEN_BUFFER_INFO visible,native;
    SMALL_RECT shrink,window;
    COORD cursor,viewport_size;
    DWORD error;
    HANDLE incoming=NULL;
    if(!GetConsoleScreenBufferInfo(frontend->logical_surface,&visible))return GetLastError();
    viewport_size=(COORD){frontend->logical_window.Right-frontend->logical_window.Left+1,
        frontend->logical_window.Bottom-frontend->logical_window.Top+1};
    /* Capability conversion operates on the current logical viewport, never
     * the host canvas. Copy before shrinking so offset viewports survive. */
    error=clone_grid(frontend->logical_surface,&incoming);if(error)return error;
    error=copy_grid(frontend->logical_surface,incoming,frontend->logical_window,(COORD){0,0});
    if(error)goto fail;
    cursor=(COORD){visible.dwCursorPosition.X-frontend->logical_window.Left,
        visible.dwCursorPosition.Y-frontend->logical_window.Top};
    if(cursor.X<0 || cursor.Y<0 || cursor.X>=viewport_size.X ||
        cursor.Y>=viewport_size.Y)cursor=(COORD){0,0};
    if(!SetConsoleCursorPosition(incoming,cursor)){error=GetLastError();goto fail;}
    if(!GetConsoleScreenBufferInfo(incoming,&native)){error=GetLastError();goto fail;}
    /* Logical viewports can exceed the host maximum after a prior handoff.
     * Only shrink the actual native view before resizing copied storage. */
    shrink=(SMALL_RECT){0,0,min(native.dwMaximumWindowSize.X,
        min(native.srWindow.Right-native.srWindow.Left+1,viewport_size.X))-1,
        min(native.dwMaximumWindowSize.Y,
        min(native.srWindow.Bottom-native.srWindow.Top+1,viewport_size.Y))-1};
    /* Window changes can resize/reflow even an inactive ConPTY buffer.
     * Preserve the copied cells at both calls, before requested conversion. */
    if(!opennt_console_resize_grid(incoming,NULL,TRUE,&shrink) ||
        !opennt_console_resize_grid(incoming,&viewport_size,FALSE,NULL)){error=GetLastError();goto fail;}
    window=(SMALL_RECT){0,0,viewport_size.X-1,viewport_size.Y-1};
    error=frontend_console_prepare_text(incoming,&window,requested);
    if(error)goto fail;
    *committed=TRUE;
    return frontend_session_commit_text(frontend,incoming,window);
fail:
    CloseHandle(incoming);return error;
}
DWORD frontend_session_project_text(frontend_session *frontend)
{
    CONSOLE_SCREEN_BUFFER_INFO logical,visible;
    CONSOLE_CURSOR_INFO shape,visible_shape;
    DWORD count,error;
    COORD cursor;
    SHORT width,height,canvas_width,canvas_height;
    SMALL_RECT source;
    if(!frontend || !frontend->logical_surface)return ERROR_INVALID_STATE;
    if(!GetConsoleScreenBufferInfo(frontend->logical_surface,&logical) ||
        !GetConsoleScreenBufferInfo(frontend->console_output,&visible) ||
        !GetConsoleCursorInfo(frontend->logical_surface,&shape) ||
        !GetConsoleCursorInfo(frontend->console_output,&visible_shape))return GetLastError();
    {
        COORD requested={frontend->logical_window.Right-frontend->logical_window.Left+1,
            frontend->logical_window.Bottom-frontend->logical_window.Top+1};
        if(frontend->attempted_canvas.X!=requested.X || frontend->attempted_canvas.Y!=requested.Y) {
            SMALL_RECT fit=visible.srWindow;
            frontend->attempted_canvas=requested;
            /* A refused/unapplied host resize is not a logical resize. Bound
             * the request to representable host storage and query its result. */
            /* Do not shrink the host canvas: an embedded terminal can retain
             * its outer rows despite that API succeeding. Unused rows belong
             * to projection clearing, not a fabricated smaller host page. */
            fit.Right=fit.Left+max(visible.srWindow.Right-visible.srWindow.Left+1,
                min(requested.X,min(visible.dwMaximumWindowSize.X,visible.dwSize.X-fit.Left)))-1;
            fit.Bottom=fit.Top+max(visible.srWindow.Bottom-visible.srWindow.Top+1,
                min(requested.Y,min(visible.dwMaximumWindowSize.Y,visible.dwSize.Y-fit.Top)))-1;
            if(memcmp(&fit,&visible.srWindow,sizeof(fit)))
                (void)SetConsoleWindowInfo(frontend->console_output,TRUE,&fit);
            if(!GetConsoleScreenBufferInfo(frontend->console_output,&visible))return GetLastError();
        }
    }
    canvas_width=visible.srWindow.Right-visible.srWindow.Left+1;
    canvas_height=visible.srWindow.Bottom-visible.srWindow.Top+1;
    width=min(canvas_width,frontend->logical_window.Right-frontend->logical_window.Left+1);
    height=min(canvas_height,frontend->logical_window.Bottom-frontend->logical_window.Top+1);
    if(width<=0 || height<=0)return ERROR_INVALID_DATA;
    source=(SMALL_RECT){frontend->logical_window.Left,frontend->logical_window.Top,
        frontend->logical_window.Left+width-1,frontend->logical_window.Top+height-1};
    /* Presentation never resizes storage to force a cursor into view. The
     * queried physical canvas only clips this copy; logical data survives. */
    {
        uint32_t palette[16];
        error=console_palette(frontend->logical_surface,palette);
        if(error)return error;
        /* Apply the committed surface's palette before its cells. The
         * frontend I/O lock holds this one Console presentation transaction. */
        error=console_set_palette(frontend->console_output,palette);
        if(error)return error;
    }
    error=copy_grid(frontend->logical_surface,frontend->console_output,
        source,
        (COORD){visible.srWindow.Left,visible.srWindow.Top});
    if(error)return error;
    if(canvas_width>width || canvas_height>height) {
        SHORT row;
        for(row=visible.srWindow.Top;row<=visible.srWindow.Bottom;++row) {
            COORD start;
            DWORD excess;
            if(row<visible.srWindow.Top+height) {
                start=(COORD){visible.srWindow.Left+width,row};
                excess=visible.srWindow.Right-start.X+1;
            } else {
                start=(COORD){visible.srWindow.Left,row};
                excess=visible.srWindow.Right-start.X+1;
            }
            if(!excess)continue;
            if(!FillConsoleOutputCharacterW(frontend->console_output,L' ',excess,start,&count))
                return GetLastError();
            if(count!=excess)return ERROR_WRITE_FAULT;
            if(!FillConsoleOutputAttribute(frontend->console_output,logical.wAttributes,
                excess,start,&count))return GetLastError();
            if(count!=excess)return ERROR_WRITE_FAULT;
        }
    }
    cursor=(COORD){logical.dwCursorPosition.X-frontend->logical_window.Left,
        logical.dwCursorPosition.Y-frontend->logical_window.Top};
    if(cursor.X<0 || cursor.Y<0 || cursor.X>=width || cursor.Y>=height)shape.bVisible=FALSE;
    else {
        cursor.X+=visible.srWindow.Left;cursor.Y+=visible.srWindow.Top;
        if(!SetConsoleCursorPosition(frontend->console_output,cursor))return GetLastError();
    }
    if(!SetConsoleCursorInfo(frontend->console_output,&shape))return GetLastError();
    return ERROR_SUCCESS;
}
/* Copied frontend transport records, serialized by io_lock. Windows still
 * owns Console processing and the guest owns its keyboard device. Grow before
 * mutation; no truncation or partial prepend on allocation failure. */
static BOOL input_trackable_key(const INPUT_RECORD *record)
{
    unsigned identity;
    return record->EventType==KEY_EVENT &&
        (record->Event.KeyEvent.wVirtualScanCode || record->Event.KeyEvent.wVirtualKeyCode!=VK_PACKET) &&
        frontend_keyboard_key_identity(&record->Event.KeyEvent,&identity);
}
static DWORD input_write(frontend_session *frontend,
    const INPUT_RECORD *records,DWORD count,BOOL prepend,uint64_t source)
{
    DWORD total,i,receipts=0;SIZE_T capacity;frontend_input_item *grown;
    if(count>MAXDWORD-frontend->input_count)return ERROR_ARITHMETIC_OVERFLOW;
    if(source)for(i=0;i<count;++i)if(input_trackable_key(&records[i]))++receipts;
    if(receipts>UINT64_MAX-frontend->input_receipt)return ERROR_ARITHMETIC_OVERFLOW;
    total=frontend->input_count+count;
    if(total>frontend->input_capacity) {
        capacity=(SIZE_T)total;
        if(capacity>((SIZE_T)-1)/sizeof(*grown)-64)return ERROR_NOT_ENOUGH_MEMORY;
        capacity+=64;
        grown=frontend->input ? HeapReAlloc(GetProcessHeap(),0,frontend->input,capacity*sizeof(*grown)) :
            HeapAlloc(GetProcessHeap(),0,capacity*sizeof(*grown));
        if(!grown)return ERROR_NOT_ENOUGH_MEMORY;
        frontend->input=grown;frontend->input_capacity=(DWORD)capacity;
    }
    /* Signal before committing the copied records. The consumer holds the
     * same lock, and an event failure therefore leaves the queue unchanged. */
    if(total && !SetEvent(frontend->input_ready))return GetLastError();
    if(count) {
        if(prepend)memmove(frontend->input+count,frontend->input,
            frontend->input_count*sizeof(*frontend->input));
        for(i=0;i<count;++i) {
            frontend_input_item *item=&frontend->input[(prepend ? 0 : frontend->input_count)+i];
            item->record=records[i];item->source=source;item->retirement=FALSE;
            item->receipt=source && input_trackable_key(&records[i]) ? ++frontend->input_receipt : 0;
        }
        frontend->input_count=total;
    }
    return ERROR_SUCCESS;
}
static DWORD window_records(void *context,const INPUT_RECORD *records,DWORD count)
{
    frontend_session *frontend=context;
    /* Both workers consume this copied queue through the same channel. */
    return input_write(frontend,records,count,FALSE,frontend->input_source);
}
static DWORD discard_retired_records(void *context,const INPUT_RECORD *records,DWORD count)
{
    (void)context;(void)records;(void)count;return ERROR_SUCCESS;
}
/* Ordered with accepted input under io_lock. The queue marker belongs to the
 * source, while a suspended channel retains its own release obligation. */
static DWORD input_retire(frontend_session *frontend)
{
    INPUT_RECORD marker={0};frontend_input_owner *entry;DWORD error;
    if(frontend->input_source==UINT64_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    error=input_write(frontend,&marker,1,FALSE,frontend->input_source);
    if(error)return error;
    frontend->input[frontend->input_count-1].retirement=TRUE;
    for(entry=frontend->input_owners;entry;entry=entry->next)
        if(entry->source==frontend->input_source) {
            entry->retired=TRUE;entry->defer=(entry->owner==frontend->owner);
        }
    ++frontend->input_source;
    return ERROR_SUCCESS;
}
static lib_bool window_input(void *context,const frontend_window_input *input)
{
    frontend_session *frontend=context;
    DWORD error;BOOL retiring;
    error=frontend_window_mouse_dispatch(&frontend->window_mouse,input,window_records,frontend);
    if(error)return FALSE;
    retiring=input->event.type==KVM_EVENT_SOURCE_RETIRED || input->event.type==KVM_EVENT_INPUT_RESET;
    if(retiring && (!frontend->keyboard.physical.source_identity ||
        frontend->keyboard.physical.source_identity==input->event.source_identity)) {
        /* Retire the library's physical/translation view without placing its
         * projected releases in the shared queue under the wrong owner. */
        error=frontend_keyboard_dispatch(&frontend->keyboard,input,discard_retired_records,frontend);
        if(error)return FALSE;
        return input_retire(frontend)==ERROR_SUCCESS;
    }
    return frontend_keyboard_dispatch(&frontend->keyboard,input,
        window_records,frontend)==ERROR_SUCCESS;
}
static DWORD window_route(void *context,BOOL window,BOOL graphics)
{
    frontend_session *frontend=context;
    (void)graphics;
    if(!window) {
        DWORD error=frontend_window_mouse_leave(&frontend->window_mouse,window_records,frontend);
        if(error)return error;
    }
    /* Drain records with their old source policy before changing visibility.
     * Guest prepend never uses this physical Console queue. */
    if(frontend->owner && frontend->window_active!=window) {
        DWORD error=collect_console(frontend);if(error)return error;
    }
    /* Recovered from the former presentation/console_route owner. Canonical
     * text remains writable off-screen; neither streams nor input move to this
     * surface. Only this frontend's presentation thread selects visibility. */
    if(window && !frontend->console_surface) {
        HANDLE surface=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
        CONSOLE_CURSOR_INFO cursor={1,FALSE};
        if(surface==INVALID_HANDLE_VALUE)return GetLastError();
        if(!SetConsoleCursorInfo(surface,&cursor)) {
            DWORD error=GetLastError();CloseHandle(surface);return error;
        }
        frontend->console_surface=surface;
    }
    if(frontend->window_active!=window && frontend->input_source==UINT64_MAX)
        return ERROR_ARITHMETIC_OVERFLOW;
    if(frontend->window_active!=window &&
        !SetConsoleActiveScreenBuffer(window ? frontend->console_surface : frontend->console_output))
        return GetLastError();
    if(frontend->window_active!=window && window) {
        DWORD error=input_retire(frontend);
        if(error) {
            if(!SetConsoleActiveScreenBuffer(frontend->console_output))return GetLastError();
            return error;
        }
    } else if(frontend->window_active!=window)++frontend->input_source;
    frontend->window_active=window;
    /* Painting must work before the user moves the mouse. Geometry may arrive
       after a forced Window selection; the frame path completes that case. */
    if(window && frontend->window_mouse.width)
        return frontend_window_mouse_enter(&frontend->window_mouse,window_records,frontend);
    return ERROR_SUCCESS;
}
/* Recover the former window_input_binding.c Console CAF debounce, with no
 * worker-global binding. Runs only after the frontend consumes a physical
 * Console record; guest peeking never triggers a policy change. */
static DWORD console_input(void *context,const INPUT_RECORD *record,BOOL *keep)
{
    frontend_session *frontend=context;
    *keep=TRUE;
    if(record->EventType==WINDOW_BUFFER_SIZE_EVENT) {
        /* A visible-canvas event is not a resize of either worker's execution
         * Console. Reproject committed state; do not forward host geometry. */
        *keep=FALSE;
        return frontend_session_project_text(frontend);
    }
    if(record->EventType==KEY_EVENT && record->Event.KeyEvent.wVirtualKeyCode=='F') {
        const KEY_EVENT_RECORD *key=&record->Event.KeyEvent;
        BOOL chord=(key->dwControlKeyState&(LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED)) &&
            (key->dwControlKeyState&(LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED));
        if(!key->bKeyDown) {
            *keep=!frontend->console_shortcut;
            frontend->console_shortcut=frontend->console_f_down=FALSE;
        } else if(frontend->console_shortcut)*keep=FALSE;
        else {
            if(!frontend->window_active && !frontend->console_f_down && chord) {
                frontend->console_shortcut=TRUE;*keep=FALSE;
                InterlockedExchange(&frontend->display_request,2);
                if(!SetEvent(frontend->changed))return GetLastError();
            }
            frontend->console_f_down=TRUE;
        }
    }
    if(record->EventType==FOCUS_EVENT && !record->Event.FocusEvent.bSetFocus)
        frontend->console_f_down=frontend->console_shortcut=FALSE;
    return ERROR_SUCCESS;
}
static DWORD collect_console(frontend_session *frontend)
{
    typedef BOOL (WINAPI *read_input_ex)(HANDLE,PINPUT_RECORD,DWORD,LPDWORD,USHORT);
    read_input_ex read_nowait=(read_input_ex)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"ReadConsoleInputExW");
    INPUT_RECORD records[64];DWORD count,i,kept,error,pending;
    if(!read_nowait)return ERROR_CALL_NOT_IMPLEMENTED;
    if(!GetNumberOfConsoleInputEvents(frontend->console_input,&pending))return GetLastError();
    while(pending) {
        DWORD amount=pending<ARRAYSIZE(records) ? pending : ARRAYSIZE(records);
        if(!read_nowait(frontend->console_input,records,amount,&count,2))return GetLastError();
        if(!count)break;
        pending-=count;kept=0;
        if(frontend->window_active)continue; /* Inactive physical source. */
        for(i=0;i<count;++i) {
            BOOL keep;
            if(records[i].EventType==MOUSE_EVENT) {
                CONSOLE_SCREEN_BUFFER_INFO canvas;
                COORD *point=&records[i].Event.MouseEvent.dwMousePosition;
                SHORT width=frontend->logical_window.Right-frontend->logical_window.Left+1;
                SHORT height=frontend->logical_window.Bottom-frontend->logical_window.Top+1;
                if(!GetConsoleScreenBufferInfo(frontend->console_output,&canvas))return GetLastError();
                point->X-=canvas.srWindow.Left;point->Y-=canvas.srWindow.Top;
                if(point->X<0 || point->Y<0 || point->X>=width || point->Y>=height ||
                    point->X>canvas.srWindow.Right-canvas.srWindow.Left ||
                    point->Y>canvas.srWindow.Bottom-canvas.srWindow.Top)continue;
                point->X+=frontend->logical_window.Left;point->Y+=frontend->logical_window.Top;
            }
            error=console_input(frontend,&records[i],&keep);if(error)return error;
            if(keep)records[kept++]=records[i];
        }
        error=input_write(frontend,records,kept,FALSE,frontend->input_source);if(error)return error;
    }
    return ERROR_SUCCESS;
}
static BOOL WINAPI frontend_control(DWORD event)
{
    BOOL handled=FALSE;
    if(event!=CTRL_C_EVENT && event!=CTRL_BREAK_EVENT)return FALSE;
    AcquireSRWLockShared(&control_lock);
    if(control_owner)
        handled=SetEvent(control_owner->control[event]);
    ReleaseSRWLockShared(&control_lock);
    return handled;
}
static DWORD present_loop(frontend_session *frontend)
{
    for(;;) {
        HANDLE waits[10]={frontend->stop,frontend->changed,frontend->refresh,
            frontend->handoff,frontend->park,frontend->return_console,
            frontend_window_wake(frontend->window),frontend->control[0],frontend->control[1]};
        DWORD error=0,wait,count=9,control;
        BOOL requested=WaitForSingleObject(frontend->refresh,0)==WAIT_OBJECT_0;
        const frontend_video *video;
        uint32_t *published;
        if(WaitForSingleObject(frontend->stop,0)==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
        if(requested)ResetEvent(frontend->refresh);
        EnterCriticalSection(&frontend->io_lock);
        /* Console control handlers cannot operate the worker or its lifetime.
         * Deliver the consumed host control gesture through the same copied
         * input queue as Window keys. The presentation thread owns ordering
         * and reports queue failures through its existing failure path. */
        for(control=0;control<2;++control) {
            if(WaitForSingleObject(frontend->control[control],0)!=WAIT_OBJECT_0)continue;
            if(!ResetEvent(frontend->control[control])) { error=GetLastError();break; }
            if(frontend->owner && !frontend->parked && !frontend->console_return_frozen) {
                INPUT_RECORD keys[4]={0};
                keys[0].EventType=KEY_EVENT;
                keys[0].Event.KeyEvent.bKeyDown=TRUE;
                keys[0].Event.KeyEvent.wRepeatCount=1;
                keys[0].Event.KeyEvent.wVirtualKeyCode=VK_CONTROL;
                keys[0].Event.KeyEvent.wVirtualScanCode=0x1d;
                keys[0].Event.KeyEvent.dwControlKeyState=LEFT_CTRL_PRESSED;
                /* Original DOS consumes scan-key transitions, not just the
                 * modifier annotation understood by a native Console. */
                keys[1]=keys[0];
                keys[1].Event.KeyEvent.wVirtualKeyCode=control ? VK_CANCEL : 'C';
                keys[1].Event.KeyEvent.wVirtualScanCode=control ? 0x46 : 0x2e;
                keys[1].Event.KeyEvent.uChar.UnicodeChar=3;
                keys[2]=keys[1];keys[2].Event.KeyEvent.bKeyDown=FALSE;
                keys[2].Event.KeyEvent.uChar.UnicodeChar=0;
                keys[3]=keys[0];keys[3].Event.KeyEvent.bKeyDown=FALSE;
                keys[3].Event.KeyEvent.dwControlKeyState=0;
                error=input_write(frontend,keys,ARRAYSIZE(keys),FALSE,0);
                if(error)break;
            }
        }
        if(WaitForSingleObject(frontend->handoff,0)==WAIT_OBJECT_0) {
            ResetEvent(frontend->handoff);
            frontend->handoff_error=apply_binding(frontend,frontend->handoff_owner,
                frontend->handoff_active);
            SetEvent(frontend->handoff_done);
        }
        if(WaitForSingleObject(frontend->park,0)==WAIT_OBJECT_0) {
            ResetEvent(frontend->park);
            frontend->park_error=frontend->owner ? ERROR_BUSY :
                frontend_window_clear(frontend->window);
            if(!frontend->park_error)
                frontend->park_error=frontend_window_select(frontend->window,FRONTEND_DISPLAY_CONSOLE);
            if(!frontend->park_error &&
                !GetConsoleMode(frontend->console_input,&frontend->parked_input_mode))
                frontend->park_error=GetLastError();
            if(!frontend->park_error && frontend->input_mode_saved &&
                !SetConsoleMode(frontend->console_input,frontend->original_input_mode))
                frontend->park_error=GetLastError();
            if(!frontend->park_error)
                frontend->park_error=restore_console_palette(frontend);
            if(!frontend->park_error) {
                frontend->parked=TRUE;
                frontend->console_f_down=frontend->console_shortcut=FALSE;
            }
            SetEvent(frontend->park_done);
        }
        if(WaitForSingleObject(frontend->return_console,0)==WAIT_OBJECT_0) {
            ResetEvent(frontend->return_console);
            /* Management must return the same physical Console state as an
             * ordinary borrowed-Console handoff before its worker receives
             * the close instruction.  Selecting the Console buffer alone
             * is insufficient: NTSRV must also hold request completion until
             * final restoration, before the outer CMD starts its next read.
             * The active channel remains bound only long enough to obtain
             * this synchronous acknowledgement; this is not an idle park. */
            frontend->return_error=restore_borrowed_console(frontend,TRUE);
            if(!frontend->return_error) {
                frontend->console_f_down=frontend->console_shortcut=FALSE;
                frontend->console_return_frozen=TRUE;
            }
            SetEvent(frontend->return_done);
        }
        if(!frontend->console_return_frozen)(void)refresh_window_title(frontend);
        if(!error && !frontend->console_return_frozen && (frontend->owner || frontend->window_active)) {
            error=collect_console(frontend);
            waits[count++]=frontend->console_input;
        }
        if(!error && frontend->window_mouse.width)
            error=frontend_window_poll(frontend->window);
        if(!error && !frontend->console_return_frozen) {
            LONG display=InterlockedExchange(&frontend->display_request,0);
            if(display)error=frontend_window_select(frontend->window,
                display==2 ? FRONTEND_DISPLAY_WINDOW : FRONTEND_DISPLAY_CONSOLE);
        }
        video=frontend->video;
        published=&frontend->video_serial;
        if(!error && !frontend->console_return_frozen && video) {
            uint32_t serial=video->published_serial;
            if(serial!=*published && (!video->pending || video->pixels)) {
                if(video->pixels) {
                    lib_u32 width=0,height=0;
                    kvm_window_frame_storage *writer=frontend_window_writer(frontend->window);
                    error=frontend_window_decode_frame(video,writer);
                    if(!error && !kvm_window_frame_size(&writer->frame,&width,&height))
                        error=ERROR_INVALID_DATA;
                    if(!error)
                        error=frontend_window_mouse_geometry(&frontend->window_mouse,width,height);
                    if(!error)error=frontend_window_present(frontend->window,
                        video->description.kind==CONSOLE_VIDEO_DIB);
                    if(!error && frontend->window_active)
                        error=frontend_window_mouse_enter(&frontend->window_mouse,window_records,frontend);
                    /* A retained frame still has the old owner's geometry.
                     * Accept Window input only after its replacement commits. */
                    if(!error)error=frontend_window_suspend_input(frontend->window,FALSE);
                } else error=frontend_window_clear(frontend->window);
                if(!error) {
                    *published=serial;
                    frontend->committed_video=video;
                    frontend->committed_video_serial=serial;
                    if(!SetEvent(frontend->video_committed))error=GetLastError();
                }
            }
        }
        LeaveCriticalSection(&frontend->io_lock);
        if(error && error!=ERROR_RETRY)return error;
        if(requested) {
            if(error==ERROR_RETRY)SetEvent(frontend->refresh);
            else SetEvent(frontend->refreshed);
        }
        wait=WaitForMultipleObjects(count,waits,FALSE,INFINITE);
        if(wait==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
        if(wait==WAIT_FAILED)return GetLastError();
    }
}
static DWORD WINAPI present(void *context)
{
    frontend_session *frontend=context;
    frontend_window_callbacks callbacks={frontend,window_input,window_route};
    DWORD error,ending;
    error=frontend_window_create(&frontend->window,&callbacks,"");
    if(!error)error=present_loop(frontend);
    ending=frontend_window_destroy(frontend->window);
    frontend->window=NULL;
    return error ? error : ending;
}
DWORD frontend_session_create(frontend_session **output)
{
    frontend_session *frontend;
    DWORD error;
    if(!output)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    frontend=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*frontend));
    if(!frontend)return ERROR_NOT_ENOUGH_MEMORY;
    frontend->input_source=1;
    InitializeCriticalSection(&frontend->io_lock);
    InitializeCriticalSection(&frontend->handoff_lock);
    frontend->console_input=CreateFileW(L"CONIN$",GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    frontend->console_output=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(frontend->console_input==INVALID_HANDLE_VALUE || frontend->console_output==INVALID_HANDLE_VALUE) {
        error=GetLastError();frontend_session_destroy(frontend);return error;
    }
    {
        CONSOLE_SCREEN_BUFFER_INFO info;
        /* Preserve the Console that the launcher handed over.  A worker's
         * first explicit frame/geometry request owns any conversion; forcing
         * 80x25 here loses scrollback and can form an invalid rectangle when
         * the current viewport is offset. */
        if(!GetConsoleScreenBufferInfo(frontend->console_output,&info)) {
            error=GetLastError();frontend_session_destroy(frontend);return error;
        }
        frontend->logical_window=info.srWindow;
        frontend->attempted_canvas=(COORD){info.srWindow.Right-info.srWindow.Left+1,
            info.srWindow.Bottom-info.srWindow.Top+1};
        if(!GetConsoleCursorInfo(frontend->console_output,&frontend->original_cursor)) {
            error=GetLastError();frontend_session_destroy(frontend);return error;
        }
        frontend->original_cursor_saved=TRUE;
        error=console_palette(frontend->console_output,frontend->original_palette);
        if(error){frontend_session_destroy(frontend);return error;}
        frontend->original_palette_saved=TRUE;
        error=clone_grid(frontend->console_output,&frontend->logical_surface);
        if(error){frontend_session_destroy(frontend);return error;}
    }
    if(!GetConsoleMode(frontend->console_input,&frontend->original_input_mode)) {
        error=GetLastError();frontend_session_destroy(frontend);return error;
    }
    frontend->input_mode_saved=TRUE;
    frontend->stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->refresh=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->refreshed=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->changed=CreateEventW(NULL,FALSE,FALSE,NULL);
    frontend->video_committed=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->park=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->park_done=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->return_console=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->return_done=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->control[0]=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->control[1]=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->handoff=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->handoff_done=CreateEventW(NULL,TRUE,FALSE,NULL);
    frontend->input_ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!frontend->stop || !frontend->refresh || !frontend->refreshed || !frontend->changed || !frontend->video_committed ||
        !frontend->park || !frontend->park_done || !frontend->return_console || !frontend->return_done ||
        !frontend->control[0] || !frontend->control[1] || !frontend->handoff || !frontend->handoff_done || !frontend->input_ready) {
        error=GetLastError();frontend_session_destroy(frontend);return error;
    }
    AcquireSRWLockExclusive(&control_lock);
    error=control_owner ? ERROR_ALREADY_EXISTS : ERROR_SUCCESS;
    if(!error) {
        if(!SetConsoleCtrlHandler(frontend_control,TRUE))error=GetLastError();
        else control_owner=frontend;
    }
    ReleaseSRWLockExclusive(&control_lock);
    if(error) { frontend_session_destroy(frontend);return error; }
    /* One visible I/O owner exists before either kind of worker attaches. */
    frontend->thread=CreateThread(NULL,0,present,frontend,0,NULL);
    if(!frontend->thread) { error=GetLastError();frontend_session_destroy(frontend);return error; }
    *output=frontend;return ERROR_SUCCESS;
}
SMALL_RECT *frontend_session_text_region(frontend_session *frontend)
{ return frontend ? &frontend->logical_window : NULL; }
DWORD frontend_session_console(frontend_session *frontend,HANDLE *input,HANDLE *output)
{
    DWORD error;
    if(!frontend || !input || !output || input==output)return ERROR_INVALID_PARAMETER;
    *input=NULL;*output=NULL;
    if(!DuplicateHandle(GetCurrentProcess(),frontend->console_input,GetCurrentProcess(),input,0,FALSE,DUPLICATE_SAME_ACCESS))
        return GetLastError();
    if(!DuplicateHandle(GetCurrentProcess(),frontend->console_output,GetCurrentProcess(),output,0,FALSE,DUPLICATE_SAME_ACCESS)) {
        error=GetLastError();CloseHandle(*input);*input=NULL;return error;
    }
    return ERROR_SUCCESS;
}
DWORD frontend_session_logical_console(frontend_session *frontend,HANDLE *output)
{
    if(!frontend || !output || !frontend->logical_surface)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    return DuplicateHandle(GetCurrentProcess(),frontend->logical_surface,GetCurrentProcess(),
        output,0,FALSE,DUPLICATE_SAME_ACCESS) ? ERROR_SUCCESS : GetLastError();
}
DWORD frontend_session_display(frontend_session *frontend,BOOL window)
{
    if(!frontend)return ERROR_INVALID_PARAMETER;
    if(WaitForSingleObject(frontend->stop,0)==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
    InterlockedExchange(&frontend->display_request,window ? 2 : 1);
    return SetEvent(frontend->changed) ? ERROR_SUCCESS : GetLastError();
}
void frontend_session_console_title_changed(frontend_session *frontend)
{
    if(frontend && frontend->changed)SetEvent(frontend->changed);
}
void frontend_session_worker_title(frontend_session *frontend,const void *owner,const char *title)
{
    if(!frontend || !owner || !title ||
        frontend->owner!=owner)return;
    strcpy_s(frontend->worker_title,sizeof(frontend->worker_title),title);
    frontend->title_owner=owner;frontend->worker_title_valid=TRUE;
    SetEvent(frontend->changed);
}
DWORD frontend_session_handoff_title(frontend_session *frontend,char *title,DWORD capacity)
{
    DWORD length,error;
    if(!frontend || !title || capacity<CONSOLE_IO_TITLE_BYTES)return ERROR_INVALID_PARAMETER;
    if(frontend->handoff_title_valid) {
        strcpy_s(title,capacity,frontend->handoff_title);return ERROR_SUCCESS;
    }
    title[0]=0;SetLastError(ERROR_SUCCESS);
    length=GetConsoleTitleA(title,capacity);error=GetLastError();
    title[capacity-1]=0;
    return length || error==ERROR_SUCCESS ? ERROR_SUCCESS : error;
}
uint32_t frontend_session_title_epoch(frontend_session *frontend)
{
    return frontend->title_epoch;
}
void frontend_session_cancel(frontend_session *frontend)
{
    if(frontend && frontend->stop) {
        SetEvent(frontend->stop);
    }
}
DWORD frontend_session_park(frontend_session *frontend)
{
    HANDLE waits[3];DWORD wait,error;
    if(!frontend)return ERROR_INVALID_PARAMETER;
    waits[0]=frontend->park_done;waits[1]=frontend->stop;waits[2]=frontend->thread;
    if(!ResetEvent(frontend->park_done) || !SetEvent(frontend->park))return GetLastError();
    wait=WaitForMultipleObjects(3,waits,FALSE,INFINITE);
    if(wait==WAIT_OBJECT_0)return frontend->park_error;
    if(wait==WAIT_OBJECT_0+1)return ERROR_OPERATION_ABORTED;
    if(wait==WAIT_FAILED)return GetLastError();
    if(!GetExitCodeThread(frontend->thread,&error))return GetLastError();
    return error ? error : ERROR_BROKEN_PIPE;
}
DWORD frontend_session_return_console(frontend_session *frontend)
{
    HANDLE waits[3];DWORD wait,error;
    if(!frontend)return ERROR_INVALID_PARAMETER;
    waits[0]=frontend->return_done;waits[1]=frontend->stop;waits[2]=frontend->thread;
    if(!ResetEvent(frontend->return_done) || !SetEvent(frontend->return_console))return GetLastError();
    /* Completion, explicit stop or thread exit settles this request. */
    wait=WaitForMultipleObjects(3,waits,FALSE,INFINITE);
    if(wait==WAIT_OBJECT_0)return frontend->return_error;
    if(wait==WAIT_OBJECT_0+1)return ERROR_OPERATION_ABORTED;
    if(wait==WAIT_FAILED)return GetLastError();
    if(!GetExitCodeThread(frontend->thread,&error))return GetLastError();
    return error ? error : ERROR_BROKEN_PIPE;
}
/* Only the original worker's block/resume edges select this binding. The
 * owner is a root-local channel address, never a process/task scheduler ID. */
static DWORD apply_binding(frontend_session *frontend,const void *owner,BOOL active)
{
    DWORD error=0,i,kept=0;
    if(active && frontend->console_return_frozen)return ERROR_NOT_READY;
    /* Exactly one actual owner. NTSRV/execution boundaries request release;
     * acquisition cannot preempt it or create a frontend scheduling queue. */
    if(active && frontend->owner==owner)return ERROR_SUCCESS;
    if(active && frontend->owner)return ERROR_BUSY;
    if(!active && frontend->owner && frontend->owner!=owner)return ERROR_BUSY;
    if(!active && !frontend->owner)return ERROR_SUCCESS;
    /* A borrowed root restores the outer CMD's cooked mode while idle. Its
     * resident worker resumes the mode it had before that temporary return. */
    if(active && frontend->parked) {
        HANDLE incoming=NULL;
        CONSOLE_SCREEN_BUFFER_INFO current;
        /* The outer shell legitimately owned the canonical page while parked.
         * Import that new page once at reacquisition, never during handoff. */
        error=GetConsoleScreenBufferInfo(frontend->console_output,&current) ?
            clone_grid(frontend->console_output,&incoming) : GetLastError();
        if(error)return error;
        CloseHandle(frontend->logical_surface);frontend->logical_surface=incoming;
        frontend->logical_window=current.srWindow;
        if(!SetConsoleMode(frontend->console_input,frontend->parked_input_mode))
            return GetLastError();
        frontend->parked=FALSE;
        frontend->handoff_title_valid=FALSE;
        ++frontend->title_epoch;
    }
    if(!active && frontend_window_graphics_visible(frontend->window))
        error=frontend_window_suspend_input(frontend->window,TRUE);
    else if(frontend->window_mouse.width)
        error=frontend_window_mode(frontend->window)==FRONTEND_DISPLAY_WINDOW ?
            frontend_window_poll(frontend->window) : frontend_window_clear(frontend->window);
    if(error)return error;
    /* Consumer-specific mouse coordinates cannot cross worker boundaries.
     * Keep unsent keyboard/focus typeahead in the one frontend queue. */
    for(i=0;i<frontend->input_count;++i) {
        WORD type=frontend->input[i].record.EventType;
        if(type!=CONSOLE_INPUT_FRAME_MOUSE && type!=MOUSE_EVENT)
            frontend->input[kept++]=frontend->input[i];
    }
    frontend->input_count=kept;
    if(!kept && !ResetEvent(frontend->input_ready))return GetLastError();
    ZeroMemory(&frontend->window_mouse,sizeof(frontend->window_mouse));
    if(!active && frontend->worker_title_valid && frontend->title_owner==owner) {
        strcpy_s(frontend->handoff_title,sizeof(frontend->handoff_title),frontend->worker_title);
        frontend->handoff_title_valid=TRUE;
    }
    if(!active) {
        /* Poll/clear above can itself retire a source. Update after it has
         * drained, otherwise its freshly marked obligations remain deferred. */
        frontend_input_owner *entry;
        for(entry=frontend->input_owners;entry;entry=entry->next)
            if(entry->owner==owner) {
                if(entry->retired)entry->defer=FALSE;
                /* Original worker returns unused input before releasing its
                 * channel. Earlier receipts cannot be returned afterward. */
                entry->baseline=entry->keys;entry->history_count=0;
            }
    }
    frontend->owner=active ? owner : NULL;
    if(active) {
        frontend_input_owner *entry;
        for(entry=frontend->input_owners;entry;entry=entry->next)
            if(entry->owner==owner && entry->retired && !entry->defer && entry->keys.held_count) {
                if(!SetEvent(frontend->input_ready))return GetLastError();
                break;
            }
    }
    frontend->title_owner=NULL;frontend->worker_title_valid=FALSE;
    frontend->video=NULL;frontend->video_serial=0;
    frontend->committed_video=NULL;frontend->committed_video_serial=0;
    ResetEvent(frontend->video_committed);
    return 0;
}
DWORD frontend_session_bind(frontend_session *frontend,const void *owner,BOOL active)
{
    HANDLE waits[3];DWORD wait,error;
    if(!frontend || !owner)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&frontend->handoff_lock);
    frontend->handoff_owner=owner;frontend->handoff_active=active;
    waits[0]=frontend->handoff_done;waits[1]=frontend->stop;waits[2]=frontend->thread;
    if(!ResetEvent(frontend->handoff_done) || !SetEvent(frontend->handoff))error=GetLastError();
    else {
        wait=WaitForMultipleObjects(3,waits,FALSE,INFINITE);
        if(wait==WAIT_OBJECT_0)error=frontend->handoff_error;
        else if(wait==WAIT_FAILED)error=GetLastError();
        else if(wait==WAIT_OBJECT_0+1)error=ERROR_OPERATION_ABORTED;
        else if(!GetExitCodeThread(frontend->thread,&error))error=GetLastError();
        else if(!error)error=ERROR_BROKEN_PIPE;
    }
    LeaveCriticalSection(&frontend->handoff_lock);
    return error;
}
DWORD frontend_session_prepare_text(frontend_session *frontend,const void *owner,COORD size,BOOL *committed)
{
    DWORD error;
    BOOL local_committed=FALSE;
    if(!committed)committed=&local_committed;
    *committed=FALSE;
    if(size.X<=0 || size.Y<=0)return ERROR_INVALID_PARAMETER;
    error=frontend_session_enter(frontend,owner);
    if(error)return error;
    error=prepare_logical_surface(frontend,size,committed);
    frontend_session_leave(frontend);
    return error;
}

DWORD frontend_session_enter(frontend_session *frontend,const void *owner)
{
    if(!frontend || !owner)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&frontend->io_lock);
    if(frontend->owner==owner && !frontend->console_return_frozen)return ERROR_SUCCESS;
    LeaveCriticalSection(&frontend->io_lock);return ERROR_NOT_READY;
}
static DWORD publish_video(frontend_session *frontend,const void *owner,
    frontend_video *video,BOOL import_text,HANDLE prepared,SMALL_RECT window,BOOL *committed)
{
    frontend_video candidate;
    console_text_configuration copy;
    HANDLE incoming=prepared;
    BOOL staged,configuration_only,configuration_changed=FALSE,palette_only=FALSE;
    BOOL palette_mutated=FALSE;
    const uint32_t *palette=NULL;
    uint32_t previous_palette[16];
    DWORD error;
    HANDLE palette_surface=NULL;
    if(committed)*committed=FALSE;
    if(!video)return ERROR_INVALID_PARAMETER;
    error=frontend_session_enter(frontend,owner);
    if(error)return error;
    candidate=*video;
    staged=video->pending && video->pending_validated;
    configuration_only=staged && video->pending_description.kind==CONSOLE_VIDEO_TEXT_CONFIGURATION;
    if(staged) {
        candidate.pending=NULL;
        if(configuration_only) {
            memcpy(&candidate.configuration.style,video->pending,sizeof(candidate.configuration.style));
            memcpy(candidate.configuration.palette,video->pending_description.palette,sizeof(candidate.configuration.palette));
            candidate.configuration_serial=video->pending_serial;
        } else {
            candidate.pixels=video->pending;
            candidate.description=video->pending_description;
            candidate.published_serial=video->pending_serial;
        }
    }
    if(!candidate.pending && (candidate.configuration_serial>candidate.published_serial ||
        (candidate.pixels && candidate.description.kind==CONSOLE_VIDEO_TEXT_FRAME))) {
        if(candidate.configuration_serial>candidate.published_serial)copy=candidate.configuration;
        else {
            memcpy(&copy.style,candidate.pixels,sizeof(copy.style));
            memcpy(copy.palette,candidate.description.palette,sizeof(copy.palette));
        }
        /* Cursor movement is not a new font/palette configuration. */
        copy.style.cursor_column=copy.style.cursor_row=0;
        copy.style.cursor_start=copy.style.cursor_height=0;
        copy.style.cursor_start1=copy.style.cursor_height1=0;copy.style.cursor_visible=0;
        if(!frontend->text_revision || memcmp(&copy,&frontend->text_configuration,sizeof(copy))) {
            if(frontend->text_revision==UINT32_MAX) {
                frontend_session_leave(frontend);return ERROR_ARITHMETIC_OVERFLOW;
            }
            configuration_changed=TRUE;
        }
    }
    if(candidate.configuration_serial>candidate.published_serial) {
        palette=candidate.configuration.palette;
        palette_only=TRUE;
    } else if(candidate.pixels && candidate.description.kind==CONSOLE_VIDEO_TEXT_FRAME)
        palette=candidate.description.palette;
    if(import_text && !configuration_only && !candidate.pending && candidate.pixels &&
        candidate.description.kind==CONSOLE_VIDEO_TEXT_FRAME) {
        error=prepare_text_frame(frontend,&candidate,palette,&incoming);
        if(error){frontend_session_leave(frontend);return error;}
        window=(SMALL_RECT){0,0,(SHORT)candidate.description.width-1,
            (SHORT)candidate.description.height-1};
    }
    /* A publication batch supplies its already prepared grid. Its frame
     * palette is still part of that same commit, not Window-only metadata. */
    if(incoming && palette) {
        if(incoming==prepared) {
            error=console_palette(incoming,previous_palette);
            if(error){frontend_session_leave(frontend);return error;}
            palette_mutated=TRUE;palette_surface=incoming;
        }
        error=console_set_palette(incoming,palette);
        if(error){if(incoming!=prepared)CloseHandle(incoming);frontend_session_leave(frontend);return error;}
    }
    if(palette_only && !incoming) {
        error=console_palette(frontend->logical_surface,previous_palette);
        if(!error) {
            palette_mutated=TRUE;palette_surface=frontend->logical_surface;
            error=console_set_palette(frontend->logical_surface,palette);
        }
        if(error){frontend_session_leave(frontend);return error;}
    }
    /* Wake before committing, while holding the renderer's lock. A failed
     * notification leaves every committed resource untouched; a successful
     * wake cannot read the candidate before this transaction releases it. */
    if(!SetEvent(frontend->changed)) {
        error=GetLastError();
        if(palette_mutated)(void)console_set_palette(palette_surface,previous_palette);
        if(incoming && !prepared)CloseHandle(incoming);
        frontend_session_leave(frontend);return error;
    }
    if(staged) {
        error=frontend_video_commit_pending(video);
        if(error){if(incoming && !prepared)CloseHandle(incoming);frontend_session_leave(frontend);return error;}
    }
    if(incoming) {
        HANDLE previous=frontend->logical_surface;
        frontend->logical_surface=incoming;
        frontend->logical_window=window;
        CloseHandle(previous);
    }
    if(configuration_changed){frontend->text_configuration=copy;++frontend->text_revision;}
    frontend->video=video;
    if(committed)*committed=TRUE;
    /* Projection can fail only after a coherent logical commit. The channel
     * must then fail closed, not pretend to roll back already released data. */
    error=(incoming || palette_only) ? frontend_session_project_text(frontend) : ERROR_SUCCESS;
    frontend_session_leave(frontend);
    return error;
}
DWORD frontend_session_video(frontend_session *frontend,const void *owner,
    frontend_video *video,BOOL import_text)
{
    return publish_video(frontend,owner,video,import_text,NULL,(SMALL_RECT){0},NULL);
}
DWORD frontend_session_present_barrier(frontend_session *frontend,const void *owner,
    const frontend_video *video,uint32_t serial,const frontend_base_cancel *cancel)
{
    HANDLE waits[5];
    if(!frontend || !owner || !video || !serial || !cancel || !cancel->stop || !cancel->worker)
        return ERROR_INVALID_PARAMETER;
    waits[0]=frontend->video_committed;waits[1]=frontend->stop;waits[2]=frontend->thread;
    waits[3]=cancel->stop;waits[4]=cancel->worker;
    for(;;) {
        DWORD wait,error;
        EnterCriticalSection(&frontend->io_lock);
        if(frontend->owner!=owner || frontend->video!=video ||
            video->published_serial<serial || frontend->console_return_frozen) {
            LeaveCriticalSection(&frontend->io_lock);return ERROR_NOT_READY;
        }
        if(frontend->committed_video==video && frontend->committed_video_serial==serial) {
            LeaveCriticalSection(&frontend->io_lock);return ERROR_SUCCESS;
        }
        /* A later presentation is not evidence that this frame reached the
         * renderer.  The release caller asked for this exact serial, so fail
         * rather than silently acknowledging a replacement frame. */
        if(frontend->committed_video==video && frontend->committed_video_serial>serial) {
            LeaveCriticalSection(&frontend->io_lock);return ERROR_NOT_READY;
        }
        /* Reset while holding the same lock that the presentation thread uses
         * to advance the frontier, so no completion can be lost between the
         * predicate and the event wait. */
        if(!ResetEvent(frontend->video_committed)) {
            error=GetLastError();LeaveCriticalSection(&frontend->io_lock);return error;
        }
        LeaveCriticalSection(&frontend->io_lock);
        wait=WaitForMultipleObjects(ARRAYSIZE(waits),waits,FALSE,INFINITE);
        if(wait==WAIT_OBJECT_0)continue;
        if(wait==WAIT_OBJECT_0+1 || wait==WAIT_OBJECT_0+3 || wait==WAIT_OBJECT_0+4)
            return ERROR_OPERATION_ABORTED;
        if(wait==WAIT_OBJECT_0+2) {
            if(!GetExitCodeThread(frontend->thread,&error))return GetLastError();
            return error ? error : ERROR_BROKEN_PIPE;
        }
        return wait==WAIT_FAILED ? GetLastError() : ERROR_BROKEN_PIPE;
    }
}
DWORD frontend_session_publish_text(frontend_session *frontend,const void *owner,
    frontend_video *video,HANDLE surface,SMALL_RECT window,BOOL *committed)
{
    if(committed)*committed=FALSE;
    if(!surface || surface==INVALID_HANDLE_VALUE || !committed)return ERROR_INVALID_PARAMETER;
    return publish_video(frontend,owner,video,FALSE,surface,window,committed);
}
void frontend_session_leave(frontend_session *frontend)
{
    LeaveCriticalSection(&frontend->io_lock);
}
void frontend_session_snapshot_begin(frontend_session *frontend)
{ EnterCriticalSection(&frontend->io_lock); }
void frontend_session_snapshot_end(frontend_session *frontend)
{ LeaveCriticalSection(&frontend->io_lock); }
BOOL frontend_session_text_frame_required(frontend_session *frontend)
{
    /* This request disables the original DOS stream path. Font handoff must
     * not request a display transition while the user remains in Console. */
    return frontend_window_mode(frontend->window)==FRONTEND_DISPLAY_WINDOW;
}
BOOL frontend_session_window_clip_owned(frontend_session *frontend)
{ return frontend->window_active; }
DWORD frontend_session_window_modal(frontend_session *frontend,BOOL acquire,DWORD count)
{ return frontend_window_modal(frontend->window,acquire,count); }
DWORD frontend_session_read_text_configuration(frontend_session *frontend,
    DWORD offset,DWORD revision,console_io_reply *reply)
{
    DWORD total=sizeof(frontend->text_configuration),count;
    if(offset>=total || (!revision && offset))return ERROR_INVALID_PARAMETER;
    if(!frontend->text_revision)return ERROR_NOT_FOUND;
    if(revision && revision!=frontend->text_revision)return ERROR_RETRY;
    count=min(total-offset,CONSOLE_IO_TILE_BYTES);
    memcpy(reply->data,(BYTE *)&frontend->text_configuration+offset,count);
    reply->bytes=count;reply->state.count=total;reply->state.mode=frontend->text_revision;
    return ERROR_SUCCESS;
}
HANDLE frontend_session_ready(frontend_session *frontend)
{
    return frontend->input_ready;
}
/* A channel can relinquish the frontend while its worker remains alive.
 * Keep its delivered physical state separate until that channel is forgotten. */
static frontend_input_owner *input_owner(frontend_session *frontend,
    const void *owner,uint64_t source,BOOL create)
{
    frontend_input_owner *entry;
    for(entry=frontend->input_owners;entry;entry=entry->next)
        if(entry->owner==owner && entry->source==source)return entry;
    if(!create)return NULL;
    entry=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*entry));
    if(!entry)return NULL;
    entry->owner=owner;entry->source=source;entry->next=frontend->input_owners;
    frontend->input_owners=entry;return entry;
}
static void input_forget_owner(frontend_session *frontend,const void *owner)
{
    frontend_input_owner **link=&frontend->input_owners;
    while(*link) {
        frontend_input_owner *entry=*link;
        if(!owner || entry->owner==owner) {
            *link=entry->next;if(entry->history)HeapFree(GetProcessHeap(),0,entry->history);
            HeapFree(GetProcessHeap(),0,entry);
        } else link=&entry->next;
    }
}
static void input_prune_released(frontend_session *frontend,const void *owner)
{
    frontend_input_owner **link=&frontend->input_owners;
    while(*link) {
        frontend_input_owner *entry=*link;
        if(entry->owner==owner && entry->source!=frontend->input_source &&
            !entry->keys.held_count && !entry->history_count) {
            *link=entry->next;if(entry->history)HeapFree(GetProcessHeap(),0,entry->history);
            HeapFree(GetProcessHeap(),0,entry);
        } else link=&entry->next;
    }
}
static DWORD input_record_transition(frontend_input_owner *entry,const KEY_EVENT_RECORD *key,uint64_t receipt)
{
    frontend_input_transition *grown;DWORD capacity;
    if(entry->history_count==entry->history_capacity) {
        capacity=entry->history_capacity ? entry->history_capacity*2u : 16u;
        if(capacity<entry->history_capacity || (SIZE_T)capacity>SIZE_MAX/sizeof(*grown))return ERROR_ARITHMETIC_OVERFLOW;
        grown=entry->history ? HeapReAlloc(GetProcessHeap(),0,entry->history,(SIZE_T)capacity*sizeof(*grown)) :
            HeapAlloc(GetProcessHeap(),0,(SIZE_T)capacity*sizeof(*grown));
        if(!grown)return ERROR_NOT_ENOUGH_MEMORY;
        entry->history=grown;entry->history_capacity=capacity;
    }
    entry->history[entry->history_count++]=(frontend_input_transition){*key,receipt,FALSE};
    return ERROR_SUCCESS;
}
static BOOL input_receipt_live(uint64_t receipt,const uint64_t *live,DWORD count)
{
    DWORD first=0,last=count;
    if(!receipt)return FALSE;
    while(first<last) {
        DWORD middle=first+(last-first)/2;
        if(live[middle]<receipt)first=middle+1;else last=middle;
    }
    return first<count && live[first]==receipt;
}
/* Reconcile the worker's bounded, returnable history with this projection.
 * Between live transitions only the last non-returnable transition for each
 * key can affect a later replay. Also retain the last global transition in
 * each interval, because it supplies the lock state. Earlier transitions
 * before the first live receipt can be folded into the baseline. */
DWORD frontend_session_input_live(frontend_session *frontend,const uint64_t *live,DWORD count)
{
    frontend_input_owner *entry;
    uint64_t sorted[CONSOLE_IO_INPUT_LIVE_CAPACITY];DWORD index;
    if(!frontend || count>CONSOLE_IO_INPUT_LIVE_CAPACITY || (count && !live))return ERROR_INVALID_PARAMETER;
    for(index=0;index<count;++index) {
        DWORD pos=index;uint64_t value=live[index];
        while(pos && sorted[pos-1]>value){sorted[pos]=sorted[pos-1];--pos;}
        sorted[pos]=value;
    }
    /* Validate every ledger before marking or folding any of them. */
    for(entry=frontend->input_owners;entry;entry=entry->next)if(entry->owner==frontend->owner) {
        DWORD i;
        if(!entry->source || (entry->baseline.source_identity &&
            entry->baseline.source_identity!=entry->source))return ERROR_INVALID_STATE;
        for(i=0;i<entry->history_count;++i)if(entry->history[i].removed!=TRUE) {
            unsigned identity;
            if(entry->history[i].removed || !frontend_keyboard_key_identity(&entry->history[i].key,&identity) ||
                identity>=ARRAYSIZE(entry->keys.held))return ERROR_INVALID_DATA;
        }
    }
    for(entry=frontend->input_owners;entry;entry=entry->next)if(entry->owner==frontend->owner && entry->history_count) {
        DWORD pending[768],global=MAXDWORD,first=entry->history_count,i,out=0;
        frontend_window_keyboard_state baseline=entry->baseline;
        for(i=0;i<ARRAYSIZE(pending);++i)pending[i]=MAXDWORD;
        for(i=entry->history_count;i>0;) {
            frontend_input_transition *item=&entry->history[--i];unsigned identity;
            if(item->removed==TRUE)continue;
            if(!frontend_keyboard_key_identity(&item->key,&identity) || identity>=ARRAYSIZE(pending))
                return ERROR_INVALID_DATA;
            if(input_receipt_live(item->receipt,sorted,count)) {
                item->removed=2;first=i;
                if(pending[identity]!=MAXDWORD)entry->history[pending[identity]].removed=2;
                if(global!=MAXDWORD)entry->history[global].removed=2;
                pending[identity]=global=MAXDWORD;
            } else {
                if(pending[identity]==MAXDWORD)pending[identity]=i;
                if(global==MAXDWORD)global=i;
            }
        }
        /* A key may have no live transition at all. Its latest event after
         * the first live receipt still contributes to the final projection. */
        for(i=0;i<ARRAYSIZE(pending);++i)
            if(pending[i]!=MAXDWORD && pending[i]>=first)entry->history[pending[i]].removed=2;
        baseline.releasing=baseline.retiring=FALSE;
        for(i=0;i<first;++i)if(entry->history[i].removed!=TRUE &&
            !frontend_keyboard_accept_record(&baseline,entry->source,&entry->history[i].key))
            return ERROR_INVALID_DATA;
        for(i=first;i<entry->history_count;++i)if(entry->history[i].removed==2) {
            frontend_input_transition item=entry->history[i];
            item.removed=FALSE;
            if(!input_receipt_live(item.receipt,sorted,count))item.receipt=0;
            entry->history[out++]=item;
        }
        entry->baseline=baseline;entry->history_count=out;
    }
    input_prune_released(frontend,frontend->owner);
    return ERROR_SUCCESS;
}
DWORD frontend_session_read_owned(frontend_session *frontend,BOOL peek,BOOL returnable,
    INPUT_RECORD *records,uint64_t *receipts,DWORD capacity,DWORD *read)
{
    frontend_session copy,*view=frontend;frontend_input_owner *entry;DWORD pos=0,out=0,error=0;
    *read=0;
    if(peek) {
        BOOL retirement=FALSE;DWORD i;
        /* Ordinary readiness/peek does not need a speculative history copy.
         * Only an encountered source boundary can synthesize extra records. */
        for(entry=frontend->input_owners;entry;entry=entry->next)
            if(entry->owner==frontend->owner && entry->retired && !entry->defer && entry->keys.held_count) {
                retirement=TRUE;break;
            }
        for(i=0;!retirement && i<frontend->input_count && i<capacity;++i)
            if(frontend->input[i].retirement)retirement=TRUE;
        if(!retirement) {
            out=min(capacity,frontend->input_count);
            for(i=0;i<out;++i) {
                records[i]=frontend->input[i].record;
                if(receipts)receipts[i]=frontend->input[i].receipt;
            }
            *read=out;return ERROR_SUCCESS;
        }
        /* Peek runs the same ordered state machine against private ledgers;
         * it must not retire keys or advance the actual queue. */
        copy=*frontend;copy.input_owners=NULL;view=&copy;
        for(entry=frontend->input_owners;entry;entry=entry->next)if(entry->owner==frontend->owner) {
            frontend_input_owner *cloned=HeapAlloc(GetProcessHeap(),0,sizeof(*cloned));
            if(!cloned){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
            *cloned=*entry;cloned->history=NULL;cloned->history_capacity=0;
            if(entry->history_count) {
                cloned->history=HeapAlloc(GetProcessHeap(),0,(SIZE_T)entry->history_count*sizeof(*cloned->history));
                if(!cloned->history){HeapFree(GetProcessHeap(),0,cloned);error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
                memcpy(cloned->history,entry->history,(SIZE_T)entry->history_count*sizeof(*cloned->history));
                cloned->history_capacity=entry->history_count;
            }
            cloned->next=view->input_owners;view->input_owners=cloned;
        }
    }
    while(out<capacity) {
        frontend_input_owner *retiring=NULL;
        for(entry=view->input_owners;entry;entry=entry->next)
            if(entry->owner==frontend->owner && entry->retired && !entry->defer && entry->keys.held_count) {
                retiring=entry;break;
            }
        if(retiring) {
            frontend_window_keyboard_state next=retiring->keys;
            if(!next.releasing)frontend_window_keyboard_release_begin(&next,TRUE);
            if(frontend_window_keyboard_release_next(&next,&records[out])) {
                uint64_t receipt;
                receipt=0;
                if(retiring->returnable) {
                    if(view->input_receipt==UINT64_MAX){error=ERROR_ARITHMETIC_OVERFLOW;break;}
                    receipt=view->input_receipt+1;
                    error=input_record_transition(retiring,&records[out].Event.KeyEvent,receipt);
                    if(error)break;
                    view->input_receipt=receipt;
                }
                if(!next.held_count) {
                    INPUT_RECORD ignored;
                    if(frontend_window_keyboard_release_next(&next,&ignored) || GetLastError()!=ERROR_NO_DATA) {
                        error=ERROR_INVALID_STATE;break;
                    }
                }
                retiring->keys=next;
                if(!retiring->returnable)retiring->baseline=next;
                if(receipts)receipts[out]=receipt;++out;continue;
            }
            if(GetLastError()!=ERROR_NO_DATA){error=GetLastError();break;}
        }
        if(pos==frontend->input_count)break;
        {
            frontend_input_item *item=&frontend->input[pos];
            if(item->retirement) {
                entry=input_owner(view,frontend->owner,item->source,FALSE);
                if(entry) {entry->retired=TRUE;entry->defer=FALSE;}
                ++pos;continue;
            }
            if(item->source && input_trackable_key(&item->record)) {
                entry=input_owner(view,frontend->owner,item->source,TRUE);
                if(!entry) {error=ERROR_NOT_ENOUGH_MEMORY;break;}
                if(entry->keys.releasing || (entry->keys.source_identity &&
                    entry->keys.source_identity!=item->source)) {error=ERROR_INVALID_STATE;break;}
                if(returnable)entry->returnable=TRUE;
                if(entry->returnable) {
                    error=input_record_transition(entry,&item->record.Event.KeyEvent,
                        returnable ? item->receipt : 0);
                    if(error)break;
                }
                if(entry && !frontend_keyboard_accept_record(&entry->keys,item->source,
                    &item->record.Event.KeyEvent)) {error=ERROR_INVALID_DATA;break;}
                if(!entry->returnable)entry->baseline=entry->keys;
            }
            records[out]=item->record;if(receipts)receipts[out]=item->receipt;++out;++pos;
        }
    }
    if(!peek) {
        BOOL pending=FALSE;
        frontend->input_count-=pos;
        memmove(frontend->input,frontend->input+pos,frontend->input_count*sizeof(*frontend->input));
        input_prune_released(frontend,frontend->owner);
        for(entry=frontend->input_owners;entry;entry=entry->next)
            if(entry->owner==frontend->owner && entry->retired && !entry->defer && entry->keys.held_count) {
                pending=TRUE;break;
            }
        if(error && out)error=ERROR_SUCCESS; /* Return a committed prefix, retry the rest. */
        if(!frontend->input_count && !pending && !ResetEvent(frontend->input_ready) && !error)error=GetLastError();
    }
    *read=out;
done:
    if(peek)input_forget_owner(view,NULL);
    return error;
}
DWORD frontend_session_read_tagged(frontend_session *frontend,BOOL peek,
    INPUT_RECORD *records,uint64_t *receipts,DWORD capacity,DWORD *read)
{
    return frontend_session_read_owned(frontend,peek,TRUE,records,receipts,capacity,read);
}
DWORD frontend_session_read(frontend_session *frontend,BOOL peek,
    INPUT_RECORD *records,DWORD capacity,DWORD *read)
{
    return frontend_session_read_tagged(frontend,peek,records,NULL,capacity,read);
}
DWORD frontend_session_prepend_tagged(frontend_session *frontend,const INPUT_RECORD *records,
    const uint64_t *receipts,DWORD count)
{
    typedef struct receipt_match {frontend_input_owner *entry;DWORD index;} receipt_match;
    receipt_match *matches=NULL;INPUT_RECORD *batch=NULL;DWORD *positions=NULL;
    BOOL *markers=NULL;DWORD i,j,error,extra=0;
    if(count>MAXDWORD-frontend->input_count)return ERROR_ARITHMETIC_OVERFLOW;
    if(receipts && count) {
        if((SIZE_T)count>SIZE_MAX/sizeof(*matches))return ERROR_NOT_ENOUGH_MEMORY;
        matches=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,(SIZE_T)count*sizeof(*matches));
        if(!matches)return ERROR_NOT_ENOUGH_MEMORY;
        for(i=0;i<count;++i)if(receipts[i]) {
            frontend_input_owner *entry;DWORD k;
            for(j=0;j<i;++j)if(receipts[j]==receipts[i]) {error=ERROR_INVALID_DATA;goto done;}
            for(entry=frontend->input_owners;entry && !matches[i].entry;entry=entry->next) {
                if(entry->owner!=frontend->owner)continue;
                for(k=0;k<entry->history_count;++k)if(!entry->history[k].removed &&
                    entry->history[k].receipt==receipts[i]) {
                    if(records[i].EventType!=KEY_EVENT ||
                        records[i].Event.KeyEvent.bKeyDown!=entry->history[k].key.bKeyDown ||
                        records[i].Event.KeyEvent.wVirtualKeyCode!=entry->history[k].key.wVirtualKeyCode) {
                        error=ERROR_INVALID_DATA;goto done;
                    }
                    matches[i].entry=entry;matches[i].index=k;break;
                }
            }
            if(!matches[i].entry) {error=ERROR_NOT_FOUND;goto done;}
        }
    }
    if(matches && count) {
        markers=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,(SIZE_T)count*sizeof(*markers));
        positions=HeapAlloc(GetProcessHeap(),0,(SIZE_T)count*sizeof(*positions));
        if(!markers || !positions){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    }
    for(i=0;matches && i<count;++i)if(matches[i].entry && matches[i].entry->retired) {
        BOOL marker=FALSE,unread=FALSE;
        uint64_t source=matches[i].entry->source;
        for(j=i+1;j<count;++j)if(matches[j].entry && matches[j].entry->source==source)break;
        if(j<count)continue; /* Place one boundary after the last returned record of this source. */
        for(j=0;j<frontend->input_count;++j)if(frontend->input[j].source==source) {
            if(frontend->input[j].retirement){marker=TRUE;break;}
            unread=TRUE;
        }
        /* If the original boundary remains, older unread source records stay
         * before it. Never insert a replacement boundary ahead of them. */
        /* A retired source cannot append more input. Its old queued records
         * must precede its original or reconstructed boundary. */
        if(unread && !marker) {error=ERROR_INVALID_STATE;goto done;}
        if(!marker){markers[i]=TRUE;++extra;}
    }
    if(extra) {
        DWORD at=0;
        if(extra>MAXDWORD-count || (SIZE_T)(count+extra)>SIZE_MAX/sizeof(*batch)) {
            error=ERROR_ARITHMETIC_OVERFLOW;goto done;
        }
        batch=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,(SIZE_T)(count+extra)*sizeof(*batch));
        if(!batch){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
        for(i=0;i<count;++i) {
            positions[i]=at;batch[at++]=records[i];
            if(markers[i])++at;
        }
    }
    /* Validate each projected ledger before changing the queue. Receipt
     * identity, not equal key contents, selects the removed transitions. */
    for(i=0;matches && i<count;++i)if(matches[i].entry) {
        frontend_input_owner *entry=matches[i].entry;frontend_window_keyboard_state next=entry->baseline;
        DWORD k;BOOL skip;
        for(j=0;j<i;++j)if(matches[j].entry==entry)break;
        if(j<i)continue;
        next.releasing=next.retiring=FALSE;
        for(k=0;k<entry->history_count;++k) {
            skip=entry->history[k].removed;
            for(j=0;!skip && j<count;++j)if(matches[j].entry==entry && matches[j].index==k)skip=TRUE;
            if(!skip && !frontend_keyboard_accept_record(&next,entry->source,&entry->history[k].key)) {
                error=ERROR_INVALID_DATA;goto done;
            }
        }
    }
    error=input_write(frontend,batch ? batch : records,count+extra,TRUE,0);
    if(error)goto done;
    for(i=0;matches && i<count;++i)if(matches[i].entry) {
        frontend_input_owner *entry=matches[i].entry;DWORD at=extra ? positions[i] : i;
        frontend->input[at].source=entry->source;frontend->input[at].receipt=receipts[i];
        if(markers[i]) {
            frontend->input[at+1].source=entry->source;
            frontend->input[at+1].retirement=TRUE;
        }
        entry->history[matches[i].index].removed=TRUE;
    }
    for(i=0;matches && i<count;++i)if(matches[i].entry) {
        frontend_input_owner *entry=matches[i].entry;frontend_window_keyboard_state next=entry->baseline;
        DWORD k;BOOL releasing=entry->keys.releasing,retiring=entry->keys.retiring;
        for(j=0;j<i;++j)if(matches[j].entry==entry)break;
        if(j<i)continue;
        next.releasing=next.retiring=FALSE;
        for(k=0;k<entry->history_count;++k)if(!entry->history[k].removed)
            (void)frontend_keyboard_accept_record(&next,entry->source,&entry->history[k].key);
        next.releasing=releasing;next.retiring=retiring;entry->keys=next;
    }
done:
    if(batch)HeapFree(GetProcessHeap(),0,batch);
    if(positions)HeapFree(GetProcessHeap(),0,positions);
    if(markers)HeapFree(GetProcessHeap(),0,markers);
    if(matches)HeapFree(GetProcessHeap(),0,matches);
    return error;
}
DWORD frontend_session_prepend(frontend_session *frontend,const INPUT_RECORD *records,DWORD count)
{
    return frontend_session_prepend_tagged(frontend,records,NULL,count);
}
void frontend_session_forget(frontend_session *frontend,const void *owner)
{
    if(!frontend)return;
    /* Retire Window input against its current owner before removing the source.
     * A stopped/failed presentation thread may refuse the handoff; the lock
     * below still detaches its borrowed channel storage before disposal. */
    (void)frontend_session_bind(frontend,owner,FALSE);
    EnterCriticalSection(&frontend->io_lock);
    input_forget_owner(frontend,owner);
    if(frontend->owner==owner) {
        frontend->owner=NULL;frontend->video=NULL;
        frontend->video_serial=0;frontend->committed_video=NULL;frontend->committed_video_serial=0;
        ResetEvent(frontend->video_committed);
        ZeroMemory(&frontend->window_mouse,sizeof(frontend->window_mouse));
    }
    SetEvent(frontend->changed);
    LeaveCriticalSection(&frontend->io_lock);
}
DWORD frontend_session_destroy(frontend_session *frontend)
{
    DWORD error=ERROR_SUCCESS;
    if(!frontend)return ERROR_SUCCESS;
    AcquireSRWLockExclusive(&control_lock);
    if(control_owner==frontend) {
        control_owner=NULL;
        SetConsoleCtrlHandler(frontend_control,FALSE);
    }
    ReleaseSRWLockExclusive(&control_lock);
    if(frontend->stop)SetEvent(frontend->stop);
    /* All resources observe the frontend stop, but closing the native Console must
     * never signal that session-wide event. */
    if(frontend->thread) { WaitForSingleObject(frontend->thread,INFINITE);CloseHandle(frontend->thread);frontend->thread=NULL; }
    /* A failed Window join retains callback storage, but must not leave the
     * outer command interpreter in window-mode input. */
    if(frontend->window)retain_first_error(&error,ERROR_BUSY);
    /* Reselect the canonical buffer even after a presentation failure. A
     * failed cleanup retains its handles for terminal process cleanup. */
    if(frontend->console_surface) {
        if(!SetConsoleActiveScreenBuffer(frontend->console_output))retain_first_error(&error,GetLastError());
        else {CloseHandle(frontend->console_surface);frontend->console_surface=NULL;}
    }
    if(frontend->logical_surface) {CloseHandle(frontend->logical_surface);frontend->logical_surface=NULL;}
    if(!frontend->parked)retain_first_error(&error,restore_console_palette(frontend));
    retain_first_error(&error,restore_cursor_shape(frontend));
    if(frontend->input_mode_saved) {
        if(!SetConsoleMode(frontend->console_input,frontend->original_input_mode))retain_first_error(&error,GetLastError());
        else frontend->input_mode_saved=FALSE;
    }
    if(error)return error; /* Retain every possibly-live callback/resource. */
    if(frontend->console_input && frontend->console_input!=INVALID_HANDLE_VALUE)CloseHandle(frontend->console_input);
    if(frontend->console_output && frontend->console_output!=INVALID_HANDLE_VALUE)CloseHandle(frontend->console_output);
    if(frontend->stop)CloseHandle(frontend->stop);
    if(frontend->refresh)CloseHandle(frontend->refresh);
    if(frontend->refreshed)CloseHandle(frontend->refreshed);
    if(frontend->changed)CloseHandle(frontend->changed);
    if(frontend->video_committed)CloseHandle(frontend->video_committed);
    if(frontend->park)CloseHandle(frontend->park);
    if(frontend->park_done)CloseHandle(frontend->park_done);
    if(frontend->return_console)CloseHandle(frontend->return_console);
    if(frontend->return_done)CloseHandle(frontend->return_done);
    if(frontend->control[0])CloseHandle(frontend->control[0]);
    if(frontend->control[1])CloseHandle(frontend->control[1]);
    if(frontend->handoff)CloseHandle(frontend->handoff);
    if(frontend->handoff_done)CloseHandle(frontend->handoff_done);
    if(frontend->input_ready)CloseHandle(frontend->input_ready);
    input_forget_owner(frontend,NULL);
    if(frontend->input)HeapFree(GetProcessHeap(),0,frontend->input);
    DeleteCriticalSection(&frontend->handoff_lock);
    DeleteCriticalSection(&frontend->io_lock);
    HeapFree(GetProcessHeap(),0,frontend);
    return error;
}
