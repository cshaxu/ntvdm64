#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kvm/window/window_interface.h"
#include "lib/window/win32/presentation.h"
#include "kvm/window/render.h"
#include <windows.h>
#include "kvm/session/session_interface.h"
static lib_status ntcon_exe_test_submit(kvm_session *, kvm_types_session_selection);
static unsigned ntcon_exe_test_publications;
static lib_status ntcon_exe_test_count_publication(kvm_session *session,kvm_session_frame_publication frame)
{
    ++ntcon_exe_test_publications;
    return kvm_session_publish_frame(session,frame);
}
#define kvm_session_publish_frame ntcon_exe_test_count_publication
#define kvm_session_request_ack ntcon_exe_test_submit
#include "session_fixture.h"
#undef kvm_session_request_ack
#undef kvm_session_publish_frame
#define NTCON_EXE_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static lib_u32 *ntcon_exe_test_text_pixels(const kvm_types_window_frame_storage *frame,lib_u32 *width,lib_u32 *height)
{
    lib_window context={0};
    lib_u32 *pixels;lib_bool valid=LIB_FALSE;lib_window_rect changed;
    if(!kvm_window_frame_size(&frame->frame,width,height))return NULL;
    pixels=calloc((size_t)*width**height,sizeof(*pixels));
    if(!pixels)return NULL;
    lib_bool rendered=kvm_window_render_frame(&frame->frame,pixels,*width,*height,&valid,&changed,&context);
    if(lib_window_win32_destroy_surface(&context.masks) || !rendered) {
        free(pixels);return NULL;
    }
    return pixels;
}


enum { NTCON_EXE_TEST_EARLY, NTCON_EXE_TEST_REJECT, NTCON_EXE_TEST_FAIL_WINDOW, NTCON_EXE_TEST_CANCEL, NTCON_EXE_TEST_BAD_REPLY };
static unsigned ntcon_exe_test_scenario,ntcon_exe_test_requests;
static ntcon_exe_frontend_session *ntcon_exe_test_owner;
static lib_status ntcon_exe_test_submit(kvm_session *kvm,kvm_types_session_selection target)
{
    ntcon_exe_frontend_session *s=ntcon_exe_test_owner;
    if(kvm!=s->kvm)abort();
    kvm_types_input_event event={.type=KVM_TYPES_EVENT_ACK,.origin={1,KVM_TYPES_INPUT_CONSOLE}};
    ++ntcon_exe_test_requests;
    if(target!=KVM_TYPES_SESSION_WINDOW)abort();
    if(ntcon_exe_test_scenario==NTCON_EXE_TEST_REJECT)return LIB_STATUS_NO_MEMORY;
    if(ntcon_exe_test_scenario==NTCON_EXE_TEST_FAIL_WINDOW)ntcon_exe_failed(s,1,LIB_STATUS_UNSUPPORTED);
    else if(ntcon_exe_test_scenario==NTCON_EXE_TEST_CANCEL)SetEvent(s->stop);
    else {
        if(!ntcon_exe_receive(s,&event) || s->awaiting!=2)abort();
        event.origin=(kvm_types_input_origin){2,KVM_TYPES_INPUT_WINDOW};
        if(!ntcon_exe_receive(s,&event) || s->awaiting!=2)abort();
        event.origin.identity=1;
        if(ntcon_exe_test_scenario==NTCON_EXE_TEST_BAD_REPLY)event.data.ack.status=LIB_STATUS_IO_ERROR;
        if(!ntcon_exe_receive(s,&event))abort();
    }
    return LIB_STATUS_OK;
}
static int ntcon_exe_test_check_ack(void)
{
    const DWORD expected[]={0,ERROR_IO_DEVICE,ERROR_OPERATION_ABORTED,ERROR_OPERATION_ABORTED,ERROR_IO_DEVICE};
    for(ntcon_exe_test_scenario=0;ntcon_exe_test_scenario<ARRAYSIZE(expected);++ntcon_exe_test_scenario) {
        const kvm_types_window_frame frame={.sequence=1,.graphics=&(kvm_types_window_graphics_frame){0}};
        ntcon_exe_frontend_session s={.window=TRUE,.frame=&frame};
        ntcon_exe_test_owner=&s;
        NTCON_EXE_TEST_CHECK(!kvm_session_create(&(kvm_session_options){.display=KVM_TYPES_SESSION_WINDOW},&s.kvm));
        NTCON_EXE_TEST_CHECK(!kvm_base_publisher_initialize(&s.publisher));
        NTCON_EXE_TEST_CHECK(!kvm_session_bind_publisher(s.kvm,&s.publisher));
        s.source[1]=1;
        s.stop=CreateEventW(NULL,TRUE,FALSE,NULL);
        s.ack=CreateEventW(NULL,FALSE,FALSE,NULL);
        NTCON_EXE_TEST_CHECK(s.stop && s.ack);
        ntcon_exe_test_requests=ntcon_exe_test_publications=0;
        s.changes=NTCON_EXE_STATE_DISPLAY;
        NTCON_EXE_TEST_CHECK(ntcon_exe_command(&s,NTCON_EXE_STATE_DRAIN)==expected[ntcon_exe_test_scenario] && ntcon_exe_test_requests==1);
        if(ntcon_exe_test_scenario==NTCON_EXE_TEST_EARLY || ntcon_exe_test_scenario==NTCON_EXE_TEST_REJECT || ntcon_exe_test_scenario==NTCON_EXE_TEST_BAD_REPLY){
            kvm_types_input_event event={.type=KVM_TYPES_EVENT_ACK,.origin={1,KVM_TYPES_INPUT_WINDOW}};
            NTCON_EXE_TEST_CHECK(ntcon_exe_receive(&s,&event) && WaitForSingleObject(s.ack,0)==WAIT_TIMEOUT);
            NTCON_EXE_TEST_CHECK(ntcon_exe_command(&s,NTCON_EXE_STATE_DRAIN)==expected[ntcon_exe_test_scenario] && ntcon_exe_test_requests==2);
        }
        NTCON_EXE_TEST_CHECK(ntcon_exe_test_publications==1); /* A second drain still requests ACK without resubmitting. */
        CloseHandle(s.ack);CloseHandle(s.stop);
        NTCON_EXE_TEST_CHECK(!kvm_session_destroy(s.kvm));
        kvm_base_publisher_dispose(&s.publisher);
        ntcon_exe_test_owner=NULL;
    }
    puts("PASS NTCON ACK identity, cancellation, failure and late reply");
    return 0;
}

static DWORD ntcon_exe_test_capture_video(compat_console_frontend_video *video,kvm_types_window_frame_storage *frame)
{
    ntcon_exe_frontend_session s={.video=*video};
    lib_bool produced;
    if(!video->pixels)return ERROR_NO_DATA;
    DWORD error=ntcon_exe_grid_stage(&s,&video->description,video->pixels);
    if(error)fprintf(stderr,"grid_stage failed %lu\n",error);
    if(!error && (s.grid.cells || s.video.pending!=video->pending))error=ERROR_INVALID_STATE;
    if(!error && (ntcon_exe_grid_capture(&s,frame,&produced) || !produced))error=ERROR_INVALID_DATA;
    ntcon_exe_grid_dispose(&s);
    return error;
}

static int ntcon_exe_test_native_grid(kvm_types_window_frame_storage *frame)
{
    ntcon_exe_frontend_session s={0};
    ntcon_exe_frontend_grid *g=&s.grid;
    lib_bool produced;
    lib_u32 width,height,*pixels;
    CHAR_INFO cells[8]={0},original[8];
    CONSOLE_CURSOR_INFO cursor={25,TRUE};
    NTCON_EXE_TEST_CHECK(!ntcon_exe_test_session_console(&s,&s.input_handle,&s.original));
    NTCON_EXE_TEST_CHECK(SetConsoleScreenBufferSize(s.original,(COORD){5001,300}));
    NTCON_EXE_TEST_CHECK(!ntcon_exe_grid_init(&s,s.original));
    s.video.configuration.palette[7]=0x0a141e;s.video.configuration.palette[15]=0x28323c;
    g->view=(SMALL_RECT){4993,299,5000,299};
    for(int i=0;i<8;++i)cells[i]=(CHAR_INFO){.Char.UnicodeChar=' ',.Attributes=7};
    cells[0].Char.UnicodeChar='A';
    cells[1].Char.UnicodeChar=0x4e2d;cells[1].Attributes|=COMMON_LVB_LEADING_BYTE;
    cells[2].Attributes|=COMMON_LVB_TRAILING_BYTE;
    cells[3].Char.UnicodeChar=0xd83d;cells[4].Char.UnicodeChar=0xde00;
    cells[5].Char.UnicodeChar=0x2500;
    cells[6].Attributes|=COMMON_LVB_UNDERSCORE;
    cells[7].Attributes=15|COMMON_LVB_UNDERSCORE;
    memcpy(original,cells,sizeof cells);
    SMALL_RECT r=g->view;
    NTCON_EXE_TEST_CHECK(WriteConsoleOutputW(s.original,cells,(COORD){8,1},(COORD){0},&r));
    NTCON_EXE_TEST_CHECK(!memcmp(original,cells,sizeof cells));
    /* The host can duplicate the wide glyph into its trailing cell on write. */
    NTCON_EXE_TEST_CHECK(ReadConsoleOutputW(s.original,original,(COORD){8,1},(COORD){0},&r));
    NTCON_EXE_TEST_CHECK(!ntcon_exe_grid_capture(&s,frame,&produced) && produced && !frame->frame.graphics);
    kvm_types_text_cell *t=frame->data.text->cells;
    NTCON_EXE_TEST_CHECK(t[0]==kvm_base_text_character('A',7,KVM_TYPES_TEXT_NARROW));
    NTCON_EXE_TEST_CHECK(t[1]==kvm_base_text_character(0x4e2d,7,KVM_TYPES_TEXT_WIDE) && t[2]==kvm_base_text_character(0,0,KVM_TYPES_TEXT_TAIL));
    NTCON_EXE_TEST_CHECK(t[3]==kvm_base_text_character(0x1f600,7,KVM_TYPES_TEXT_WIDE) && t[4]==t[2]);
    NTCON_EXE_TEST_CHECK(t[5]==kvm_base_text_character(0x2500,7,KVM_TYPES_TEXT_NARROW));
    pixels=ntcon_exe_test_text_pixels(frame,&width,&height);
    NTCON_EXE_TEST_CHECK(pixels && width==64 && height==KVM_TYPES_TEXT_FONT_DEFAULT_HEIGHT);
    NTCON_EXE_TEST_CHECK(pixels[(height-1)*width+48]==0x0a141e && pixels[(height-1)*width+56]==0x28323c);
    free(pixels);
    struct {compat_console_native_frame frame;CHAR_INFO row[8];} native={.frame={
        .state={.left=4993,.right=5000,.top=299,.bottom=299,.width=5001,.height=300,
                .cursor_size=25,.pointer_x=4,.pointer_y=0},.rows={1}}};
    memcpy(native.row,original,sizeof original);
    compat_console_video_description d={.kind=COMPAT_CONSOLE_VIDEO_NATIVE,.width=8,.height=1,.depth=32,.stride=32,.bytes=sizeof native};
    NTCON_EXE_TEST_CHECK(!ntcon_exe_grid_stage(&s,&d,(BYTE *)&native));
    s.video.pixels=(BYTE *)&native;s.video.description=d;
    NTCON_EXE_TEST_CHECK(!ntcon_exe_grid_capture(&s,frame,&produced) && produced);
    NTCON_EXE_TEST_CHECK(kvm_base_text_attribute(frame->data.text->cells[3])==(7^0x77));
    NTCON_EXE_TEST_CHECK(ReadConsoleOutputW(s.original,cells,(COORD){8,1},(COORD){0},&r) && !memcmp(cells,original,sizeof cells));
    NTCON_EXE_TEST_CHECK(!memcmp(native.row,original,sizeof original));
    s.video.pixels=NULL;
    NTCON_EXE_TEST_CHECK(SetConsoleCursorInfo(s.original,&cursor) && SetConsoleCursorPosition(s.original,(COORD){4,2}));
    NTCON_EXE_TEST_CHECK(!ntcon_exe_grid_init(&s,s.original));
    g->view=ntcon_exe_grid_rect((COORD){120,30});
    NTCON_EXE_TEST_CHECK(!ntcon_exe_grid_capture(&s,frame,&produced) && produced && frame->data.text->cursor_mode==KVM_TYPES_CURSOR_HOST);
    NTCON_EXE_TEST_CHECK(frame->data.text->cursor[0].height==(height+3)/4);
    lib_window_rect display={0,0,960,30*height},rect;
    NTCON_EXE_TEST_CHECK(kvm_window_cursor_rect(&frame->frame,&display,&rect) && rect.left==32 && rect.right==40 && rect.bottom>rect.top);
    g->view=ntcon_exe_grid_rect((COORD){160,96});
    NTCON_EXE_TEST_CHECK(!ntcon_exe_grid_capture(&s,frame,&produced) && produced && !kvm_base_window_frame_validate(&frame->frame));
    NTCON_EXE_TEST_CHECK(frame->data.text->text_columns==160 && frame->data.text->text_rows==96);
    /* Window limits belong to the I/O contract, not to the shared renderer. */
    d.width=161;d.height=96;d.stride=644;
    NTCON_EXE_TEST_CHECK(compat_console_frontend_video_begin(&s.video,1,&d)==ERROR_INVALID_DATA);
    d.width=160;d.height=97;d.stride=640;
    NTCON_EXE_TEST_CHECK(compat_console_frontend_video_begin(&s.video,1,&d)==ERROR_INVALID_DATA);
    NTCON_EXE_TEST_CHECK(g->view.Right==159 && g->view.Bottom==95);
    CloseHandle(s.original);CloseHandle(s.input_handle);
    ntcon_exe_grid_dispose(&s);
    return 0;
}

int main(void)
{
    NTCON_EXE_TEST_CHECK(!ntcon_exe_test_check_ack());
    kvm_types_window_frame_storage *frame = calloc(1, sizeof(*frame));
    lib_u32 *pixels = calloc(1280u * 3072u, sizeof(*pixels));
    lib_u32 width, height;
    lib_bool valid = LIB_FALSE;
    lib_window_rect changed = {0};
    compat_console_frontend_video video = {0};
    compat_console_video_description description = {9, 2, 4, 1, 8, {0}};
    BYTE dib[8] = {0x80, 0x80, 0xee, 0xee, 0x40, 0, 0xee, 0xee};
    /* CREATE_NO_WINDOW prohibits shrinking a buffer. Use a private ConHost. */
    FreeConsole();
    NTCON_EXE_TEST_CHECK(AllocConsole());ShowWindow(GetConsoleWindow(),SW_HIDE);
    NTCON_EXE_TEST_CHECK(frame && pixels);
    NTCON_EXE_TEST_CHECK(!ntcon_exe_test_native_grid(frame));
    description.palette[1] = 0x2468ac;
    NTCON_EXE_TEST_CHECK(compat_console_frontend_video_begin(&video, 1, &description) == ERROR_SUCCESS);
    NTCON_EXE_TEST_CHECK(compat_console_test_video_data(&video, 1, 0, dib, 4) == ERROR_SUCCESS);
    NTCON_EXE_TEST_CHECK(ntcon_exe_test_capture_video(&video, frame) == ERROR_NO_DATA);
    NTCON_EXE_TEST_CHECK(compat_console_test_video_data(&video, 1, 4, dib + 4, 4) == ERROR_SUCCESS);
    NTCON_EXE_TEST_CHECK(ntcon_exe_test_capture_video(&video, frame) == ERROR_SUCCESS);
    NTCON_EXE_TEST_CHECK(frame->data.graphics->width == 9 && frame->data.graphics->stride == 9 && frame->data.graphics->height == 2);
    NTCON_EXE_TEST_CHECK(frame->data.graphics->pixels[0] == 0x2468ac && frame->data.graphics->pixels[8] == 0x2468ac);
    NTCON_EXE_TEST_CHECK(frame->data.graphics->pixels[9] == 0 && frame->data.graphics->pixels[10] == 0x2468ac);
    NTCON_EXE_TEST_CHECK(compat_console_frontend_video_begin(&video, 2, &description) == ERROR_SUCCESS);
    NTCON_EXE_TEST_CHECK(ntcon_exe_test_capture_video(&video, frame) == ERROR_SUCCESS); /* Retain complete frame. */
    NTCON_EXE_TEST_CHECK(compat_console_frontend_video_text(&video, 3) == ERROR_SUCCESS);
    NTCON_EXE_TEST_CHECK(ntcon_exe_test_capture_video(&video, frame) == ERROR_NO_DATA);
    description.width = 3; description.depth = 8;
    description.palette[0xee]=0x123456;description.palette[0x40]=0x654321;
    NTCON_EXE_TEST_CHECK(compat_console_frontend_video_begin(&video, 4, &description) == ERROR_SUCCESS);
    NTCON_EXE_TEST_CHECK(compat_console_test_video_data(&video, 4, 0, dib, 8) == ERROR_SUCCESS);
    NTCON_EXE_TEST_CHECK(ntcon_exe_test_capture_video(&video, frame) == ERROR_SUCCESS);
    NTCON_EXE_TEST_CHECK(frame->data.graphics->pixels[2] == 0x123456 && frame->data.graphics->pixels[3] == 0x654321);
    compat_console_frontend_video_dispose(&video);
    {
        compat_console_video_description text={80,50,160,0,0,{0},COMPAT_CONSOLE_VIDEO_TEXT_FRAME};
        compat_console_text_style *style;BYTE *payload;
        text.bytes=sizeof(compat_console_text_style)+text.stride*text.height;
        payload=calloc(1,text.bytes);NTCON_EXE_TEST_CHECK(payload);style=(compat_console_text_style *)payload;
        style->font_height=8;style->attribute_font_select=1;
        style->fonts[1][65][7]=1;text.palette[9]=0x123456;
        payload[sizeof(*style)+(49*80+79)*2]=65;
        payload[sizeof(*style)+(49*80+79)*2+1]=9;
        NTCON_EXE_TEST_CHECK(!compat_console_frontend_video_begin(&video,1,&text));
        NTCON_EXE_TEST_CHECK(!compat_console_test_video_data(&video,1,0,payload,16384));
        NTCON_EXE_TEST_CHECK(ntcon_exe_test_capture_video(&video,frame)==ERROR_NO_DATA);
        NTCON_EXE_TEST_CHECK(!compat_console_test_video_data(&video,1,16384,payload+16384,text.bytes-16384));
        NTCON_EXE_TEST_CHECK(!ntcon_exe_test_capture_video(&video,frame) && !frame->frame.graphics);
        NTCON_EXE_TEST_CHECK(frame->data.text->text_rows==50 && frame->data.text->font_height==8);
        valid=LIB_FALSE;
        NTCON_EXE_TEST_CHECK(kvm_window_render_frame(&frame->frame,pixels,640,400,&valid,&changed,NULL));
        NTCON_EXE_TEST_CHECK(pixels[399*640+639]==0x123456);
        NTCON_EXE_TEST_CHECK(!compat_console_frontend_video_begin(&video,2,&text));
        style->font_height=33;
        NTCON_EXE_TEST_CHECK(compat_console_test_video_data(&video,2,0,payload,text.bytes)==ERROR_INVALID_DATA);
        NTCON_EXE_TEST_CHECK(video.published_serial==1 && !ntcon_exe_test_capture_video(&video,frame));
        style->font_height=8;style->cursor_start=INT32_MAX;
        NTCON_EXE_TEST_CHECK(!compat_console_frontend_video_begin(&video,3,&text));
        NTCON_EXE_TEST_CHECK(compat_console_test_video_data(&video,3,0,payload,text.bytes)==ERROR_INVALID_DATA);
        NTCON_EXE_TEST_CHECK(video.published_serial==1);
        style->cursor_start=0;text.height=25;text.bytes=sizeof(*style)+160*25;
        style->font_height=20;style->fonts[0][65][19]=1;style->attribute_font_select=0;
        payload[sizeof(*style)]=65;payload[sizeof(*style)+1]=9;
        NTCON_EXE_TEST_CHECK(!compat_console_frontend_video_begin(&video,4,&text));
        NTCON_EXE_TEST_CHECK(!compat_console_test_video_data(&video,4,0,payload,text.bytes));
        NTCON_EXE_TEST_CHECK(!ntcon_exe_test_capture_video(&video,frame) && !frame->frame.graphics);
        valid=LIB_FALSE;
        NTCON_EXE_TEST_CHECK(kvm_window_render_frame(&frame->frame,pixels,640,500,&valid,&changed,NULL));
        NTCON_EXE_TEST_CHECK(pixels[19*640+7]==0x123456);
        --text.bytes;
        NTCON_EXE_TEST_CHECK(compat_console_frontend_video_begin(&video,5,&text)==ERROR_INVALID_DATA);
        /* Text transport is not subject to the 768-line DIB limit. The
         * unchanged library directly renders 80x50 with a 16-line font. */
        text.height=50;text.bytes=sizeof(*style)+160*50;
        style->font_height=16;style->attribute_font_select=1;
        style->fonts[1][65][15]=1;
        NTCON_EXE_TEST_CHECK(!compat_console_frontend_video_begin(&video,6,&text));
        NTCON_EXE_TEST_CHECK(!compat_console_test_video_data(&video,6,0,payload,text.bytes));
        NTCON_EXE_TEST_CHECK(!ntcon_exe_test_capture_video(&video,frame) && !frame->frame.graphics);
        NTCON_EXE_TEST_CHECK(frame->data.text->text_rows==50 && frame->data.text->font_height==16);
        valid=LIB_FALSE;
        NTCON_EXE_TEST_CHECK(kvm_window_render_frame(&frame->frame,pixels,640,800,&valid,&changed,NULL));
        NTCON_EXE_TEST_CHECK(pixels[799*640+639]==0x123456);
        free(payload);compat_console_frontend_video_dispose(&video);
        /* The normal native 16-line font plus a per-cell underline must not
         * turn a supported 80x50 TEXT page into an oversized DIB. */
        text.stride=240;text.bytes=sizeof(*style)+text.stride*50;
        payload=calloc(1,text.bytes);NTCON_EXE_TEST_CHECK(payload);style=(compat_console_text_style *)payload;
        style->font_height=16;text.palette[7]=0xabcdef;
        for(unsigned cell=0;cell<4000;++cell) {
            payload[sizeof(*style)+cell*3]=' ';
            payload[sizeof(*style)+cell*3+1]=7;
        }
        payload[sizeof(*style)+3999*3+2]=COMPAT_CONSOLE_TEXT_UNDERLINE;
        NTCON_EXE_TEST_CHECK(!compat_console_frontend_video_begin(&video,1,&text));
        NTCON_EXE_TEST_CHECK(!compat_console_test_video_data(&video,1,0,payload,text.bytes));
        NTCON_EXE_TEST_CHECK(!ntcon_exe_test_capture_video(&video,frame) && !frame->frame.graphics);
        valid=LIB_FALSE;
        NTCON_EXE_TEST_CHECK(kvm_window_render_frame(&frame->frame,pixels,640,800,&valid,&changed,NULL));
        NTCON_EXE_TEST_CHECK(pixels[799*640+639]==0xabcdef && pixels[799*640+631]==0);
        NTCON_EXE_TEST_CHECK(pixels[798*640+639]==0);
        NTCON_EXE_TEST_CHECK(payload[sizeof(*style)+3999*3]==' ' && style->fonts[0][' '][15]==0);
        style->attribute_font_select=1;
        for(unsigned glyph=0;glyph<256;++glyph)for(unsigned line=0;line<16;++line) {
            style->fonts[0][glyph][line]=(BYTE)(glyph+line);
            style->fonts[1][glyph][line]=(BYTE)(glyph+line+1);
        }
        for(unsigned cell=0;cell<4000;++cell) {
            payload[sizeof(*style)+cell*3]=(BYTE)(cell%256);
            payload[sizeof(*style)+cell*3+1]=7;
            payload[sizeof(*style)+cell*3+2]=cell>=256 && cell<512 ? COMPAT_CONSOLE_TEXT_UNDERLINE : 0;
        }
        NTCON_EXE_TEST_CHECK(!compat_console_frontend_video_begin(&video,2,&text));
        NTCON_EXE_TEST_CHECK(!compat_console_test_video_data(&video,2,0,payload,text.bytes));
        NTCON_EXE_TEST_CHECK(!ntcon_exe_test_capture_video(&video,frame) && !frame->frame.graphics);
        for(unsigned cell=0;cell<512;++cell) {
            kvm_types_text_cell mapped=frame->data.text->cells[(cell/80)*frame->data.text->stride+cell%80];
            const lib_u8 *font=kvm_base_text_symbol(mapped)>=KVM_TYPES_TEXT_GLYPH_BASE+256 ? frame->data.text->font->secondary : frame->data.text->font->primary;
            NTCON_EXE_TEST_CHECK((kvm_base_text_attribute(mapped)&255)==7);
            for(unsigned line=0;line<16;++line)
                NTCON_EXE_TEST_CHECK(font[(kvm_base_text_symbol(mapped)&255)*KVM_TYPES_WINDOW_FONT_HEIGHT+line]==
                    (BYTE)(cell%256+line));
            NTCON_EXE_TEST_CHECK((unsigned)(kvm_base_text_attribute(mapped)>>8)==
                (cell>=256 ? (unsigned)COMPAT_CONSOLE_TEXT_UNDERLINE : 0u));
        }
        /* Styles are stored per cell, so a 513th distinct glyph/style
         * combination no longer exhausts the two source font banks. */
        payload[sizeof(*style)+512*3+1]=15;
        NTCON_EXE_TEST_CHECK(!compat_console_frontend_video_begin(&video,3,&text));
        NTCON_EXE_TEST_CHECK(!compat_console_test_video_data(&video,3,0,payload,text.bytes));
        NTCON_EXE_TEST_CHECK(!ntcon_exe_test_capture_video(&video,frame) && !frame->frame.graphics);
        NTCON_EXE_TEST_CHECK(style->fonts[0][0][15]==15 && style->fonts[1][0][15]==16);
        free(payload);compat_console_frontend_video_dispose(&video);
        puts("PASS copied DOS text: complete-frame publication, 80x50 dual font, tall glyph text and malformed frame retention");
    }
    {
        compat_console_video_description text={120,30,360,0,0,{0},COMPAT_CONSOLE_VIDEO_TEXT_FRAME};
        compat_console_text_style *style;BYTE *payload;
        lib_window_rect display={0,0,960,960},cursors[2];
        text.bytes=sizeof(compat_console_text_style)+text.stride*text.height;
        payload=calloc(1,text.bytes);NTCON_EXE_TEST_CHECK(payload);
        style=(compat_console_text_style *)payload;style->font_height=32;
        style->cursor_column=1;style->cursor_row=1;style->cursor_visible=TRUE;
        style->cursor_start=30;style->cursor_height=2;
        style->cursor_start1=0;style->cursor_height1=2;
        style->fonts[0][65][31]=0x80;
        payload[sizeof(*style)+(120+1)*3]=65;
        payload[sizeof(*style)+(120+1)*3+1]=7;
        payload[sizeof(*style)+(120+1)*3+2]=COMPAT_CONSOLE_TEXT_UNDERLINE;
        text.palette[7]=0xffffff;
        NTCON_EXE_TEST_CHECK(!compat_console_frontend_video_begin(&video,11,&text));
        NTCON_EXE_TEST_CHECK(!compat_console_test_video_data(&video,11,0,payload,text.bytes));
        NTCON_EXE_TEST_CHECK(!ntcon_exe_test_capture_video(&video,frame) && !frame->frame.graphics);
        NTCON_EXE_TEST_CHECK(kvm_window_frame_size(&frame->frame,&width,&height) && width==960 && height==960);
        NTCON_EXE_TEST_CHECK(kvm_window_cursor_rects(&frame->frame,&display,cursors)==2);
        NTCON_EXE_TEST_CHECK(cursors[0].top==32 && cursors[0].bottom==34 &&
            cursors[1].top==62 && cursors[1].bottom==64);
        valid=LIB_FALSE;
        NTCON_EXE_TEST_CHECK(kvm_window_render_frame(&frame->frame,pixels,width,height,&valid,&changed,NULL));
        NTCON_EXE_TEST_CHECK(pixels[63*width+8]==0xffffff && pixels[32*width+8]==0);
        free(payload);compat_console_frontend_video_dispose(&video);
    }
    puts("PASS native 160-column text; oversized protocol view rejected without font shrinking");
    FreeConsole();
    free(pixels); kvm_base_window_frame_release(frame); free(frame);
    puts("PASS frontend frames: partial/complete/TEXT, monochrome/top-down/padding, native viewport/scrollback/underline/cursor");
    return 0;
}
