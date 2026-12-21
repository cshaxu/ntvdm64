/* Same request ordering/frame protocol as ntvdm-exe/win32/console_client.c.
 * No guest context, original Console-close policy or frontend ownership here. */
#include "presentation.h"
#include "ntvwm-exe/native_console_publication.h"
#include "console_state.h"
#include <stddef.h>
#include <string.h>
#include <limits.h>
static BOOL native_sample_same(const native_publication *left,const native_publication *right,
    const console_text_style *font)
{
    if(!left || left->total!=right->total ||
        memcmp(&left->info.dwSize,&right->info.dwSize,sizeof(COORD)) ||
        memcmp(&left->info.dwCursorPosition,&right->info.dwCursorPosition,sizeof(COORD)) ||
        memcmp(&left->info.srWindow,&right->info.srWindow,sizeof(SMALL_RECT)) ||
        left->info.wAttributes!=right->info.wAttributes ||
        left->cursor.dwSize!=right->cursor.dwSize ||
        left->cursor.bVisible!=right->cursor.bVisible ||
        left->title_read!=right->title_read ||
        memcmp(left->title,right->title,sizeof(left->title)) ||
        memcmp(left->info.ColorTable,right->info.ColorTable,sizeof(left->info.ColorTable)) ||
        memcmp(&left->pointer,&right->pointer,sizeof(COORD)))return FALSE;
    /* Packing replaces every cursor field and uses fixed CP437 glyphs. */
    const console_text_style *old=(const console_text_style *)
        ((const CHAR_INFO *)(left+1)+left->total);
    return old->font_height==font->font_height &&
        old->attribute_font_select==font->attribute_font_select &&
        !memcmp(old->fonts,font->fonts,sizeof(old->fonts));
}
static void native_sample_clear(ntvwm_presentation *client)
{
    if(client->captured)HeapFree(GetProcessHeap(),0,client->captured);
    client->captured=NULL;
}
DWORD ntvwm_presentation_open(HANDLE pipe,HANDLE frontend,HANDLE stop,DWORD generation,
    ntvwm_presentation **output)
{
    ntvwm_presentation *client;DWORD error;
    if(!output)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    if(!pipe || pipe==INVALID_HANDLE_VALUE || !frontend || !generation)return ERROR_INVALID_PARAMETER;
    client=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*client));
    if(!client)return ERROR_NOT_ENOUGH_MEMORY;
    error=ntcon_worker_client_init(&client->channel,pipe,frontend,stop,generation);
    if(error) { HeapFree(GetProcessHeap(),0,client);return error; }
    InitializeCriticalSection(&client->lock);
    client->publisher=worker_base_publication_create(ntvwm_publish_copy,client,stop);
    if(!client->publisher) {
        error=GetLastError();ntvwm_presentation_close(client);return error;
    }
    *output=client;return ERROR_SUCCESS;
}
void ntvwm_presentation_close(ntvwm_presentation *client)
{
    if(!client)return;
    /* Caller has drained ownership, or signalled the borrowed channel stop.
     * Never join under the transport lock; its callback acquires that lock. */
    worker_base_publication_destroy(client->publisher);
    native_sample_clear(client);
    ntvwm_publication_set_cells(client,NULL,0,0);
    ntcon_worker_client_dispose(&client->channel);DeleteCriticalSection(&client->lock);
    HeapFree(GetProcessHeap(),0,client);
}
DWORD ntvwm_presentation_input(ntvwm_presentation *client,HANDLE input,DWORD *accepted)
{
    console_io_request request={0};console_io_reply reply;
    INPUT_RECORD records[CONSOLE_IO_INPUT_CAPACITY*2];DWORD error,index,count=0;
    BOOL mouse_geometry_read=FALSE;
    if(!client || !accepted || !input || input==INVALID_HANDLE_VALUE)return ERROR_INVALID_PARAMETER;
    *accepted=0;
    request.operation=CONSOLE_IO_READ_INPUT;request.state.count=CONSOLE_IO_INPUT_CAPACITY;
    EnterCriticalSection(&client->lock);
    error=ntvwm_presentation_exchange(client,&request,&reply);
    if(!error && (reply.error || reply.state.count>CONSOLE_IO_INPUT_CAPACITY ||
        reply.bytes!=reply.state.count*sizeof(console_io_input)))error=ERROR_INVALID_DATA;
    for(index=0;!error && index<reply.state.count;++index) {
        console_io_input wire;
        memcpy(&wire,reply.data+index*sizeof(wire),sizeof(wire));
        if(!mouse_geometry_read &&
            (wire.type==CONSOLE_INPUT_FRAME_MOUSE || wire.type==MOUSE_EVENT)) {
            CONSOLE_SCREEN_BUFFER_INFO info;
            HANDLE output=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
                FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
            /* Input does not require a stable output-frame snapshot. Native
             * scrolling between capture's two reads formerly killed the
             * worker after it had already dequeued ordinary keyboard input.
             * Only mouse mapping needs the current viewport, read once. */
            if(output==INVALID_HANDLE_VALUE)error=GetLastError();
            else {
                if(!GetConsoleScreenBufferInfo(output,&info))error=GetLastError();
                CloseHandle(output);
                if(!error)error=ntvwm_mouse_geometry(&client->mouse,info.srWindow,
                    client->has_handoff_font ? client->handoff_font.font_height : 16);
            }
            if(error)break;
            mouse_geometry_read=TRUE;
        }
        if(wire.type==CONSOLE_INPUT_FRAME_MOUSE) {
            console_frame_mouse_input frame;DWORD generated=0;
            INPUT_RECORD decoded;
            if(!ntcon_worker_decode_input(&wire,&decoded)) {
                error=ERROR_INVALID_DATA;break;
            }
            memcpy(&frame,&decoded.Event,sizeof(frame));
            error=ntvwm_mouse_input(&client->mouse,&frame,records+count,&generated);
            count+=generated;
        } else {
            if(!ntcon_worker_decode_input(&wire,&records[count]))error=ERROR_INVALID_DATA;
            else {
                if(wire.type==MOUSE_EVENT && client->mouse.ready) {
                    ntvwm_mouse *mouse=&client->mouse;
                    mouse->x=max(0,min(wire.x-mouse->viewport.Left,
                        mouse->viewport.Right-mouse->viewport.Left))*8;
                    mouse->y=max(0,min(wire.y-mouse->viewport.Top,
                        mouse->viewport.Bottom-mouse->viewport.Top))*mouse->font_height;
                    mouse->buttons=wire.buttons&0xffff;mouse->visible=FALSE;
                }
                ++count;
            }
        }
    }
    if(!error && count)error=ntvwm_input_write(input,records,count,accepted);
    /* Once removed from the frontend queue, an ambiguous failed batch cannot
     * be retried. Retain the failure rather than duplicate delivered keys. */
    if(error && error!=ERROR_NOT_READY && error!=ERROR_BUSY)client->channel.failure=error;
    LeaveCriticalSection(&client->lock);return error;
}
DWORD ntvwm_presentation_capture(ntvwm_presentation *client,const console_text_style *font)
{
    ntvwm_capture capture={0};CHAR_INFO *cells=NULL;BYTE *payload=NULL;
    native_publication sample={0};
    console_video_description description={0};DWORD error,total,offset=0,count;
    if(!client || !font)return ERROR_INVALID_PARAMETER;
    error=ntvwm_capture_begin(&capture);
    if(error)return error;
    SetLastError(ERROR_SUCCESS);
    if(GetConsoleTitleA(sample.title,sizeof(sample.title)) || GetLastError()==ERROR_SUCCESS) {
        sample.title[sizeof(sample.title)-1]=0;sample.title_read=TRUE;
    }
    total=(DWORD)capture.info.dwSize.X*(DWORD)capture.info.dwSize.Y;
    if(client->has_handoff_font)font=&client->handoff_font;
    ntvwm_mouse mouse=client->mouse;
    error=ntvwm_mouse_geometry(&mouse,capture.info.srWindow,font->font_height);
    if(error)goto done;
    sample.info=capture.info;sample.cursor=capture.cursor;sample.total=total;
    sample.pointer=ntvwm_pointer_cell(&mouse);

    /* Keep the verified prefix of the previous capture independent of
     * committed cells. The asynchronous publisher may drop pending frames. */
    const CHAR_INFO *previous=native_sample_same(client->captured,&sample,font)
        ? (const CHAR_INFO *)(client->captured+1) : NULL;
    CHAR_INFO tile[4096];
    while(offset<total) {
        DWORD capacity=min(total-offset,4096u);
        error=ntvwm_capture_read(&capture,offset,cells?cells+offset:tile,capacity,&count);
        if(error)goto done;
        if(!cells && (!previous || memcmp(previous+offset,tile,count*sizeof(*cells)))) {
            cells=HeapAlloc(GetProcessHeap(),0,(SIZE_T)total*sizeof(*cells));
            if(!cells){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
            if(offset)memcpy(cells,previous,offset*sizeof(*cells));
            memcpy(cells+offset,tile,count*sizeof(*cells));
        }
        offset+=count;
    }
    client->mouse=mouse;
    if(!cells)goto done;
    error=ntvwm_text_frame_pack(&capture.info,&capture.cursor,cells,total,font,&description,&payload);
    if(!error)ntvwm_mouse_compose(&client->mouse,&description,payload);
    if(error)goto done;
    {
        SIZE_T cell_bytes=(SIZE_T)total*sizeof(*cells),bytes;
        native_publication *snapshot;
        if(cell_bytes>SIZE_MAX-sizeof(*snapshot) ||
            description.bytes>SIZE_MAX-sizeof(*snapshot)-cell_bytes) {
            error=ERROR_ARITHMETIC_OVERFLOW;goto done;
        }
        bytes=sizeof(*snapshot)+cell_bytes+description.bytes;
        sample.description=description;
        snapshot=HeapAlloc(GetProcessHeap(),0,bytes);
        if(!snapshot){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
        memcpy(snapshot,&sample,sizeof(sample));
        memcpy(snapshot+1,cells,cell_bytes);
        memcpy((BYTE *)(snapshot+1)+cell_bytes,payload,description.bytes);
        error=worker_base_publication_submit(client->publisher,snapshot,bytes,FALSE);
        if(error)HeapFree(GetProcessHeap(),0,snapshot);
        else {
            native_sample_clear(client);
            client->captured=snapshot;
        }
    }
done:
    if(payload)HeapFree(GetProcessHeap(),0,payload);
    if(cells)HeapFree(GetProcessHeap(),0,cells);
    ntvwm_trace_error("capture",0,error);
    ntvwm_capture_end(&capture);return error;
}

static DWORD read_configuration(ntvwm_presentation *client,console_text_configuration *configuration,BOOL *found)
{
    console_io_request request={0};console_io_reply reply;
    DWORD offset=0,revision=0,error;
    *found=FALSE;
    while(offset<sizeof(*configuration)) {
        request.operation=CONSOLE_IO_READ_TEXT_CONFIGURATION;
        request.state.count=offset;request.state.mode=revision;
        error=ntvwm_presentation_exchange(client,&request,&reply);
        if(error==ERROR_NOT_FOUND && !offset)return ERROR_SUCCESS;
        if(error)return error;
        if(!reply.state.mode || (revision && revision!=reply.state.mode) ||
            reply.state.count!=sizeof(*configuration) ||
            reply.bytes!=min(sizeof(*configuration)-offset,CONSOLE_IO_TILE_BYTES))return ERROR_INVALID_DATA;
        revision=reply.state.mode;
        memcpy((BYTE *)configuration+offset,reply.data,reply.bytes);offset+=reply.bytes;
    }
    if(!configuration->style.font_height || configuration->style.font_height>32 ||
        configuration->style.attribute_font_select>1)return ERROR_INVALID_DATA;
    *found=TRUE;return ERROR_SUCCESS;
}
DWORD ntvwm_presentation_begin(ntvwm_presentation *client,HANDLE output)
{
    console_io_request request={0};console_io_reply reply;
    console_io_state screen;
    CONSOLE_SCREEN_BUFFER_INFOEX info={sizeof(info)};
    CONSOLE_CURSOR_INFO cursor;
    console_text_configuration configuration;
    BOOL has_configuration=FALSE,snapshot_held=FALSE;
    CHAR_INFO *cells=NULL;
    DWORD error,total,offset=0,width,count,index;
    if(!client || !output || output==INVALID_HANDLE_VALUE)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&client->lock);
    request.operation=CONSOLE_IO_SNAPSHOT_BEGIN;
    error=ntvwm_presentation_exchange(client,&request,&reply);
    if(error)goto done;
    snapshot_held=TRUE;
    request.operation=CONSOLE_IO_SCREEN_INFO;
    error=ntvwm_presentation_exchange(client,&request,&reply);
    if(error)goto done;
    screen=reply.state;
    if(screen.width<=0 || screen.width>SHRT_MAX || screen.height<=0 || screen.height>SHRT_MAX ||
        screen.x<0 || screen.x>=screen.width || screen.y<0 || screen.y>=screen.height ||
        screen.left<0 || screen.top<0 || screen.right<screen.left || screen.bottom<screen.top ||
        screen.right>=screen.width || screen.bottom>=screen.height || screen.attribute>UINT16_MAX) {
        error=ERROR_INVALID_DATA;goto done;
    }
    width=(DWORD)screen.width;total=width*(DWORD)screen.height;
    if(total>SIZE_MAX/sizeof(*cells)) {error=ERROR_ARITHMETIC_OVERFLOW;goto done;}
    cells=HeapAlloc(GetProcessHeap(),0,(SIZE_T)total*sizeof(*cells));
    if(!cells) {error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    request.operation=CONSOLE_IO_GET_CURSOR_INFO;
    error=ntvwm_presentation_exchange(client,&request,&reply);
    if(error)goto done;
    if(!reply.state.cursor_size || reply.state.cursor_size>100 || reply.state.cursor_visible>1) {
        error=ERROR_INVALID_DATA;goto done;
    }
    cursor.dwSize=reply.state.cursor_size;cursor.bVisible=reply.state.cursor_visible;
    while(offset<total) {
        SMALL_RECT tile;
        COORD size=ntvwm_cell_tile(width,offset,min(total-offset,CONSOLE_IO_TILE_BYTES/sizeof(*cells)),&tile);
        count=(DWORD)size.X*size.Y;
        request.operation=CONSOLE_IO_READ_CELLS_W;
        request.state.width=size.X;request.state.height=size.Y;
        request.state.left=tile.Left;request.state.right=tile.Right;
        request.state.top=tile.Top;request.state.bottom=tile.Bottom;
        error=ntvwm_presentation_exchange(client,&request,&reply);
        if(error)goto done;
        if(reply.bytes!=count*sizeof(console_io_cell) || reply.state.left!=request.state.left ||
            reply.state.right!=request.state.right || reply.state.top!=request.state.top ||
            reply.state.bottom!=request.state.bottom) {error=ERROR_RETRY;goto done;}
        C_ASSERT(sizeof(CHAR_INFO)==sizeof(console_io_cell));
        C_ASSERT(offsetof(CHAR_INFO,Attributes)==offsetof(console_io_cell,attribute));
        memcpy(cells+offset,reply.data,reply.bytes);
        offset+=count;
    }
    ZeroMemory(&request,sizeof(request));request.operation=CONSOLE_IO_SCREEN_INFO;
    error=ntvwm_presentation_exchange(client,&request,&reply);
    if(error)goto done;
    if(memcmp(&screen,&reply.state,sizeof(screen))) {error=ERROR_RETRY;goto done;}
    error=read_configuration(client,&configuration,&has_configuration);
    if(error)goto done;
    ZeroMemory(&request,sizeof(request));request.operation=CONSOLE_IO_GET_HANDOFF_TITLE_A;
    error=ntvwm_presentation_exchange(client,&request,&reply);
    if(error)goto done;
    if(!reply.bytes || reply.bytes>CONSOLE_IO_TITLE_BYTES ||
        memchr(reply.data,0,reply.bytes)!=reply.data+reply.bytes-1) {error=ERROR_INVALID_DATA;goto done;}
    if(!SetConsoleTitleA((const char *)reply.data)) {error=GetLastError();goto done;}
    ZeroMemory(&request,sizeof(request));request.operation=CONSOLE_IO_SNAPSHOT_END;
    error=ntvwm_presentation_exchange(client,&request,&reply);
    snapshot_held=FALSE;
    if(error)goto done;
    if(!GetConsoleScreenBufferInfoEx(output,&info)) {error=GetLastError();goto done;}
    /* The acknowledged logical grid is the entire current handoff state.
     * Neither old native storage nor history matching may bias its origin. */
    if(has_configuration)for(index=0;index<16;++index) {
        DWORD rgb=configuration.palette[index];
        if(rgb>0xffffff) {error=ERROR_INVALID_DATA;goto done;}
        info.ColorTable[index]=RGB((rgb>>16)&255,(rgb>>8)&255,rgb&255);
    }
    info.dwSize.X=(SHORT)screen.width;info.dwSize.Y=(SHORT)screen.height;
    info.dwCursorPosition.X=(SHORT)screen.x;info.dwCursorPosition.Y=(SHORT)screen.y;
    info.srWindow.Left=(SHORT)screen.left;info.srWindow.Top=(SHORT)screen.top;
    info.srWindow.Right=(SHORT)screen.right;info.srWindow.Bottom=(SHORT)screen.bottom;
    info.wAttributes=(WORD)screen.attribute;
    error=ntvwm_screen_apply(output,&info,&cursor);
    for(offset=0;!error && offset<total;offset+=count) {
        COORD size=ntvwm_cell_tile(width,offset,min(total-offset,CONSOLE_IO_TILE_BYTES/sizeof(*cells)),NULL);
        count=(DWORD)size.X*size.Y;
        error=ntvwm_cells_write(output,offset,cells+offset,count);
    }
    /* Seed is the acknowledged common screen. Publish subsequent changes,
     * not thousands of unchanged scrollback rows on every input iteration. */
    if(!error) {
        client->has_handoff_font=has_configuration;
        if(has_configuration)client->handoff_font=configuration.style;
        ntvwm_publication_set_cells(client,cells,total,width);
        cells=NULL;
        client->mouse.visible=FALSE;client->mouse.buttons=0;
        error=ntvwm_mouse_geometry(&client->mouse,info.srWindow,
            has_configuration ? configuration.style.font_height : 16);
    }
done:
    if(snapshot_held) {
        DWORD release;
        ZeroMemory(&request,sizeof(request));request.operation=CONSOLE_IO_SNAPSHOT_END;
        release=ntvwm_presentation_exchange(client,&request,&reply);
        if(!error)error=release;
    }
    if(cells)HeapFree(GetProcessHeap(),0,cells);
    if(!error) {
        ZeroMemory(&request,sizeof(request));
        request.operation=CONSOLE_IO_SET_MODE;request.state.input=1;
        request.state.mode=ENABLE_WINDOW_INPUT|ENABLE_MOUSE_INPUT|ENABLE_EXTENDED_FLAGS;
        error=ntvwm_presentation_exchange(client,&request,&reply);
    }
    /* A new frontend must receive its first complete source sample even
     * when its hidden Console still matches the previous owner. */
    if(!error)native_sample_clear(client);
    LeaveCriticalSection(&client->lock);
    if(!error)error=worker_base_publication_active(client->publisher,TRUE);
    return error;
}
/* Return only records still present in an empty native Console, never replay
 * consumed input. Same PREPEND_KEYS wire shape as console_client.c. The caller
 * serializes execution admission and has stopped this endpoint's input pump. */
static DWORD return_unused_input(ntvwm_presentation *client)
{
    HANDLE input=GetStdHandle(STD_INPUT_HANDLE);
    DWORD pending=0,read=0,error=0,index,keys=0;
    INPUT_RECORD *records=NULL;
    /* Input ownership is transferred by the direct command's handoff.
     * A Console process snapshot cannot establish task membership. */
    if(!GetNumberOfConsoleInputEvents(input,&pending))return GetLastError();
    if(!pending)return 0;
    if(pending>SIZE_MAX/sizeof(*records))return ERROR_ARITHMETIC_OVERFLOW;
    records=HeapAlloc(GetProcessHeap(),0,pending*sizeof(*records));
    if(!records)return ERROR_NOT_ENOUGH_MEMORY;
    if(!ReadConsoleInputW(input,records,pending,&read))error=GetLastError();
    for(index=0;!error && index<read;++index)
        if(records[index].EventType==KEY_EVENT)records[keys++]=records[index];
    /* Prepend batches from the tail so the resulting queue remains FIFO. */
    while(!error && keys) {
        console_io_reply reply;
        DWORD count=min(keys,CONSOLE_IO_INPUT_CAPACITY),base=keys-count;
        error=ntcon_worker_prepend_keys_tagged(&client->channel,records+base,NULL,count,&reply);
        if(!error && !reply.result)error=reply.error ? reply.error : ERROR_GEN_FAILURE;
        if(!error && reply.state.count!=count)error=ERROR_WRITE_FAULT;
        keys=base;
    }
    HeapFree(GetProcessHeap(),0,records);return error;
}
static DWORD final_capture(ntvwm_presentation *client,const console_text_style *font)
{
    DWORD error,attempt;
    /* Bounded optimistic acquisition, not a settling deadline. A rejected
     * geometry is never published; do not sleep while holding the I/O owner. */
    for(attempt=0;attempt<8;++attempt) {
        error=ntvwm_presentation_capture(client,font);
        if(error!=ERROR_RETRY)break;
    }
    return error;
}
DWORD ntvwm_presentation_flush(ntvwm_presentation *client,const console_text_style *font)
{
    console_io_request request={0};console_io_reply reply;
    DWORD error,resume;
    if(!client || !font)return ERROR_INVALID_PARAMETER;
    error=worker_base_publication_active(client->publisher,FALSE);
    if(error)return error;
    error=final_capture(client,font);
    if(!error) {
        request.operation=CONSOLE_IO_BARRIER;
        error=ntvwm_presentation_exchange(client,&request,&reply);
    }
    resume=worker_base_publication_active(client->publisher,TRUE);
    return error ? error : resume;
}
DWORD ntvwm_presentation_end(ntvwm_presentation *client,const console_text_style *font)
{
    console_io_request request={0};console_io_reply reply;DWORD error;
    if(!client || !font)return ERROR_INVALID_PARAMETER;
    /* Disable/drain outside the channel lock. A callback may currently hold
     * that lock. Fresh final capture below is synchronous and uncapped. */
    error=worker_base_publication_active(client->publisher,FALSE);
    if(error)return error;
    {
        console_frame_mouse_input leave={0};INPUT_RECORD records[2];DWORD count=0,written=0;
        leave.action=CONSOLE_MOUSE_LEAVE;
        error=client->mouse.ready ? ntvwm_mouse_input(&client->mouse,&leave,records,&count) : 0;
        if(!error && count)error=ntvwm_input_write(GetStdHandle(STD_INPUT_HANDLE),records,count,&written);
    }
    /* A native target may resize during capture. Restart from a fresh
     * snapshot before returning unused input or releasing ownership. */
    if(!error)error=final_capture(client,font);
    if(!error)error=return_unused_input(client);
    if(!error) {
        request.operation=CONSOLE_IO_WINDOW_QUERY;
        request.state.mode=CONSOLE_WINDOW_PRESENTATION_ONLY;
        error=ntvwm_presentation_exchange(client,&request,&reply);
        if(!error) {
            BOOL cells_only=reply.state.left && !client->has_handoff_font;
            ZeroMemory(&request,sizeof(request));
            /* VM cell transactions were applied at PUBLICATION_END and have
             * no video serial. NTCON still requires its exact visible frame. */
            request.operation=cells_only ? CONSOLE_IO_BARRIER : CONSOLE_IO_PRESENT_BARRIER;
            if(!cells_only)request.state.mode=client->channel.video_serial;
            error=ntvwm_presentation_exchange(client,&request,&reply);
        }
    }
    client->title_valid=FALSE;
    return error;
}
