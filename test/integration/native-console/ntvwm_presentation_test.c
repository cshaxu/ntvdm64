#include "ntvwm-exe/presentation.h"
#include "ntvwm-exe/console_state.h"
#include "../../compat/console/video_fixture_interface.h"
#include "ntvwm-exe/native_publication.h"
#include <limits.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
static FILE *log_file;
static unsigned checks,failures;
static unsigned pack_count;
DWORD fixture_pack(const CONSOLE_SCREEN_BUFFER_INFOEX *info,const CONSOLE_CURSOR_INFO *cursor,
    const CHAR_INFO *cells,DWORD total,const compat_console_text_style *font,
    compat_console_video_description *description,BYTE **payload)
{
    ++pack_count;
    return ntvwm_exe_text_frame_pack(info,cursor,cells,total,font,description,payload);
}
/* Observe packing and substitute acquisition failures in the fixture object.
 * Normal cases still acquire the real Console and use the real pipe peer. */
static unsigned capture_attempts,capture_retries;
static DWORD capture_error;
DWORD fixture_capture_begin(ntvwm_exe_capture *capture)
{
    ++capture_attempts;
    if(capture_retries) {
        --capture_retries;ZeroMemory(capture,sizeof(*capture));return ERROR_RETRY;
    }
    if(capture_error) {ZeroMemory(capture,sizeof(*capture));return capture_error;}
    return ntvwm_exe_capture_begin(capture);
}
#define CHECK(x) do { ++checks; if(!(x)){++failures;fprintf(log_file,"FAIL %d %s\n",__LINE__,#x);} } while(0)
typedef struct peer_state {
    HANDLE pipe;
    HANDLE publication_ack;
    unsigned mode,calls;
    BOOL physical;
    UINT codepage;
    WORD first_glyph,edited;
    compat_console_io_cell row[20];
    DWORD revision,barrier;
    unsigned snapshot_begins,snapshot_ends;
    unsigned publication_begins,publication_ends,publication_aborts;
    unsigned titles,cell_writes,rows_written,frames,changes;
    WORD hidden;
    BOOL region_prepared;
    int32_t region_width,region_height;
    compat_console_io_state screen;
    compat_console_frontend_video video;
    compat_console_io_input returned[2*COMPAT_CONSOLE_IO_INPUT_CAPACITY+3];
    DWORD returned_count;
    LONG page_shift;
} peer_state;
static BOOL transfer(HANDLE pipe,BOOL write,void *data,DWORD bytes)
{
    BYTE *cursor=data;DWORD done;
    while(bytes) {
        if(!(write ? WriteFile(pipe,cursor,bytes,&done,NULL) : ReadFile(pipe,cursor,bytes,&done,NULL)) || !done)
            return FALSE;
        cursor+=done;bytes-=done;
    }
    return TRUE;
}
static DWORD WINAPI peer(void *context)
{
    peer_state *state=context;DWORD sequence=0;
    compat_console_io_request request={0};
    BYTE reply_data[COMPAT_CONSOLE_IO_TILE_BYTES];
    for(;;) {
        compat_console_io_reply reply={0};DWORD error=0;BOOL video_part,video_final=FALSE;
        if(request.data) { HeapFree(GetProcessHeap(),0,request.data);request.data=NULL; }
        if(!transfer(state->pipe,FALSE,&request,COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES))break;
        if(request.bytes>COMPAT_CONSOLE_IO_MAX_DATA_BYTES || request.version!=COMPAT_CONSOLE_IO_VERSION ||
            request.generation!=17 || request.sequence!=++sequence)return ERROR_INVALID_DATA;
        if(request.bytes) {
            request.data=HeapAlloc(GetProcessHeap(),0,request.bytes);
            if(!request.data)return ERROR_NOT_ENOUGH_MEMORY;
        }
        if(request.bytes && !transfer(state->pipe,FALSE,request.data,request.bytes))return ERROR_BROKEN_PIPE;
        reply.data=reply_data;
        video_part=request.operation==COMPAT_CONSOLE_IO_VIDEO_DATA;
        if(video_part && state->video.pending && request.state.mode==state->video.pending_serial &&
            request.state.count==state->video.received && request.bytes==
                state->video.pending_description.bytes-state->video.received)
            video_final=TRUE;
        ++state->calls;
        if(state->physical && ((state->mode!=13 && (request.operation==COMPAT_CONSOLE_IO_VIDEO_BEGIN ||
            request.operation==COMPAT_CONSOLE_IO_PRESENT_BARRIER)) || request.operation==COMPAT_CONSOLE_IO_WRITE_CELLS_W))return ERROR_INVALID_FUNCTION;
        if(state->mode==0) {
            /* This case calls the generic barrier explicitly below; the
             * sequence-specific final barrier belongs to presentation_end. */
            static const DWORD expected[]={COMPAT_CONSOLE_IO_READ_INPUT,COMPAT_CONSOLE_IO_VIDEO_BEGIN,
                COMPAT_CONSOLE_IO_VIDEO_DATA,COMPAT_CONSOLE_IO_BARRIER};
            if(sequence>ARRAYSIZE(expected) || request.operation!=expected[sequence-1])
                return ERROR_INVALID_FUNCTION;
        }
        if(request.operation==COMPAT_CONSOLE_IO_WRITE_CELLS_W || request.operation==COMPAT_CONSOLE_IO_WRITE_CELLS_A)++state->cell_writes;
        /* The sender must never acquire the frontend implicitly. */
        if(request.operation==38)return ERROR_INVALID_FUNCTION; /* Retired activation. */
        if(state->mode==0 || (state->mode==6 && sequence<=6)) {
            if(sequence==1 && request.operation==COMPAT_CONSOLE_IO_READ_INPUT)error=ERROR_NOT_READY;
            else if(request.operation==COMPAT_CONSOLE_IO_VIDEO_BEGIN) {
                compat_console_video_description description;
                if(request.bytes!=sizeof(description))return ERROR_INVALID_DATA;
                memcpy(&description,request.data,sizeof(description));
                error=compat_console_frontend_video_begin(&state->video,request.state.mode,&description);
            } else if(request.operation==COMPAT_CONSOLE_IO_VIDEO_DATA)
                error=compat_console_test_video_data(&state->video,request.state.mode,request.state.count,
                    request.data,request.bytes);
            else if(request.operation==COMPAT_CONSOLE_IO_PRESENT_BARRIER) {
                if(!request.state.mode || request.state.mode!=state->video.serial)
                    return ERROR_INVALID_DATA;
            } else if(request.operation!=COMPAT_CONSOLE_IO_BARRIER && state->mode!=6)return ERROR_INVALID_FUNCTION;
        }
        reply.version=COMPAT_CONSOLE_IO_VERSION;reply.generation=17;reply.sequence=sequence;
        reply.result=error==0;reply.error=error;
        if(state->mode==7 || state->mode==8 || state->mode==19) {
            compat_console_io_input events[3]={0};
            if(request.operation!=COMPAT_CONSOLE_IO_READ_INPUT)return ERROR_INVALID_FUNCTION;
            events[0].type=KEY_EVENT;events[0].event.key.key_down=1;events[0].event.key.repeat=1;
            events[0].event.key.virtual_key='A';events[0].event.key.scan=30;events[0].event.key.character='a';
            events[1]=events[0];events[1].event.key.key_down=0;
            events[2].type=MOUSE_EVENT;events[2].event.mouse.x=3;events[2].event.mouse.y=2;
            events[2].event.mouse.flags=MOUSE_MOVED;
            if(state->mode==8)events[2].type=0xffffu;
            if(state->mode==19) {
                ZeroMemory(events,sizeof(events));
                events[0].type=events[1].type=events[2].type=COMPAT_CONSOLE_INPUT_FRAME_MOUSE;
                events[0].event.frame.width=events[1].event.frame.width=640;
                events[0].event.frame.height=events[1].event.frame.height=400;
                events[0].event.frame.action=CONSOLE_MOUSE_ENTER;
                events[1].event.frame.action=COMPAT_CONSOLE_MOUSE_MOVE;events[1].event.frame.dx=INT_MAX;events[1].event.frame.dy=INT_MAX;
                events[1].event.frame.buttons=1;events[1].event.frame.control=SHIFT_PRESSED;
                events[2].event.frame.action=CONSOLE_MOUSE_LEAVE;
            }
            reply.state.count=3;reply.bytes=sizeof(events);
            memcpy(reply.data,events,sizeof(events));
        }
        if((state->mode>=9 && state->mode<=16) || state->mode==20 || state->mode==21 ||
            (state->mode==6 && sequence>6)) {
            if(request.operation==COMPAT_CONSOLE_IO_DOS_SNAPSHOT)return ERROR_INVALID_DATA;
            if(request.operation==COMPAT_CONSOLE_IO_PUBLICATION_BEGIN) {
                if(state->publication_begins!=state->publication_ends+state->publication_aborts)error=ERROR_BUSY;
                else {
                    if(!state->physical || request.bytes || request.state.mode || request.state.width || request.state.height)
                        return ERROR_INVALID_DATA;
                    ++state->publication_begins;state->region_prepared=FALSE;
                }
            } else if(request.operation==COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION) {
                if(!state->physical ||
                    state->publication_begins!=state->publication_ends+state->publication_aborts+1 ||
                    request.state.width<=0 || request.state.height<=0)return ERROR_INVALID_DATA;
                state->region_prepared=TRUE;
                state->region_width=request.state.width;state->region_height=request.state.height;
            } else if(request.operation==COMPAT_CONSOLE_IO_PUBLICATION_END || request.operation==COMPAT_CONSOLE_IO_PUBLICATION_ABORT) {
                if(state->publication_begins!=state->publication_ends+state->publication_aborts+1)error=ERROR_INVALID_STATE;
                else if(request.operation==COMPAT_CONSOLE_IO_PUBLICATION_END){
                    if(!state->physical || request.bytes || request.state.mode)return ERROR_INVALID_DATA;
                    ++state->publication_ends;
                }
                else ++state->publication_aborts;
            } else if(request.operation==COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN || request.operation==COMPAT_CONSOLE_IO_SNAPSHOT_END) {
                BOOL begin=request.operation==COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN;
                if(state->snapshot_begins!=state->snapshot_ends+!begin)error=begin?ERROR_BUSY:ERROR_INVALID_STATE;
                else if(begin)++state->snapshot_begins;
                else ++state->snapshot_ends;
                reply.state=state->screen;
                reply.state.mode=state->physical;
                reply.state.cursor_size=state->mode==12?0:25;
                reply.state.cursor_visible=1;
                if(!begin && state->mode==10)reply.state.x=5;
            } else if(request.operation==COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A) {
                static const char title[]="handoff title";
                memcpy(reply.data,title,sizeof(title));reply.bytes=sizeof(title);
            } else if(request.operation==COMPAT_CONSOLE_IO_PUBLISH_TITLE_A) {
                if(state->mode==21)error=ERROR_NOT_READY;
                else {
                if(!request.bytes || request.bytes>COMPAT_CONSOLE_IO_TITLE_BYTES ||
                    request.data[request.bytes-1] ||
                    strlen((const char *)request.data)+1!=request.bytes)return ERROR_INVALID_DATA;
                ++state->titles;
                }
            } else if(request.operation==COMPAT_CONSOLE_IO_SCREEN_INFO || request.operation==COMPAT_CONSOLE_IO_GET_CURSOR_INFO) {
                return ERROR_INVALID_FUNCTION; /* No separate metadata reads in v37. */
            } else if(request.operation==COMPAT_CONSOLE_IO_CURSOR_POSITION) {
                if(!state->physical)return ERROR_INVALID_FUNCTION;
                state->screen.x=request.state.x;state->screen.y=request.state.y;
            } else if(request.operation==COMPAT_CONSOLE_IO_CURSOR_INFO) {
                if(!state->physical)return ERROR_INVALID_FUNCTION;
                state->screen.cursor_visible=request.state.cursor_visible;
            } else if(request.operation==COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION) {
                if(state->mode<13)error=ERROR_NOT_FOUND;
                else {
                    compat_console_text_configuration configuration={0};DWORD offset=request.state.count;
                    configuration.style.font_height=state->mode==15 ? 33 : 16;
                    memset(configuration.style.fonts,0xa5,sizeof(configuration.style.fonts));
                    configuration.palette[1]=0x123456;
                    if(offset>=sizeof(configuration))return ERROR_INVALID_DATA;
                    reply.state.mode=state->mode==14 && offset ? 8 : 7;
                    reply.state.count=sizeof(configuration);
                    reply.bytes=min(sizeof(configuration)-offset,COMPAT_CONSOLE_IO_TILE_BYTES);
                    memcpy(reply.data,(BYTE *)&configuration+offset,reply.bytes);
                }
            } else if(request.operation==COMPAT_CONSOLE_IO_CODE_PAGE) {
                reply.state.count=state->codepage;
            } else if(request.operation==COMPAT_CONSOLE_IO_WRITE_CELLS_A || request.operation==COMPAT_CONSOLE_IO_WRITE_CELLS_W) {
                if(!state->physical || request.operation!=COMPAT_CONSOLE_IO_WRITE_CELLS_A)return ERROR_INVALID_FUNCTION;
                if(request.bytes>COMPAT_CONSOLE_IO_TILE_BYTES || request.state.height<1 || request.state.width<1 ||
                    request.bytes!=request.state.width*request.state.height*sizeof(compat_console_io_cell) ||
                    request.state.bottom!=request.state.top+request.state.height-1)return ERROR_INVALID_DATA;
                state->rows_written+=request.state.height;
                if((state->physical && (request.state.height!=1 || !state->region_prepared)) || request.state.left<0 ||
                    request.state.top<0 || request.state.right>=state->region_width ||
                    request.state.bottom>=state->region_height)return ERROR_INVALID_DATA;
                if(!request.state.top && request.bytes>=sizeof(compat_console_io_cell)) {
                    compat_console_io_cell first;memcpy(&first,request.data,sizeof(first));
                    state->first_glyph=first.character;
                    if(request.bytes==sizeof state->row)memcpy(state->row,request.data,sizeof state->row);
                }
                if(request.state.left<=4 && request.state.right>=4 && request.state.top<=2 && request.state.bottom>=2){
                    DWORD index=(2-request.state.top)*request.state.width+4-request.state.left;
                    state->edited=((compat_console_io_cell *)request.data)[index].character;
                }
            } else if(request.operation==COMPAT_CONSOLE_IO_READ_CELLS_W) {
                DWORD i;
                if(request.state.width!=20 || request.state.height<1 || request.state.top<0 ||
                    request.state.top+request.state.height>8)return ERROR_INVALID_DATA;
                reply.state=request.state;reply.bytes=20*request.state.height*sizeof(compat_console_io_cell);
                for(i=0;i<20*(DWORD)request.state.height;++i) {
                    compat_console_io_cell cell={(uint16_t)('A'+request.state.top+i/20+
                        InterlockedCompareExchange(&state->page_shift,0,0)),7};
                    memcpy(reply.data+i*sizeof(cell),&cell,sizeof(cell));
                }
            } else if(request.operation==COMPAT_CONSOLE_IO_PREPEND_KEYS && state->mode==16) {
                DWORD count=request.state.count;
                if(!count || count>COMPAT_CONSOLE_IO_INPUT_CAPACITY ||
                    request.bytes!=count*sizeof(compat_console_io_input) ||
                    count>ARRAYSIZE(state->returned)-state->returned_count)return ERROR_INVALID_DATA;
                memmove(state->returned+count,state->returned,state->returned_count*sizeof(compat_console_io_input));
                memcpy(state->returned,request.data,request.bytes);state->returned_count+=count;
                reply.state.count=count;
            } else if(request.operation==COMPAT_CONSOLE_IO_PRESENT_BARRIER){
                state->barrier=request.state.mode;
                if(!state->barrier || state->barrier!=(state->physical?state->video.published_serial:state->revision))
                    return ERROR_INVALID_DATA;
            } else if(request.operation==COMPAT_CONSOLE_IO_VIDEO_BEGIN) {
                compat_console_video_description description;
                if(request.bytes!=sizeof(description))return ERROR_INVALID_DATA;
                memcpy(&description,request.data,sizeof(description));
                if(description.kind==COMPAT_CONSOLE_VIDEO_SNAPSHOT){
                    if(state->physical || state->publication_begins!=state->publication_ends)return ERROR_INVALID_DATA;
                    ++state->publication_begins;
                }else if(!state->physical && description.kind!=COMPAT_CONSOLE_VIDEO_NATIVE)return ERROR_INVALID_DATA;
                error=compat_console_frontend_video_begin(&state->video,request.state.mode,&description);
            } else if(request.operation==COMPAT_CONSOLE_IO_VIDEO_DATA){
                error=compat_console_test_video_data(&state->video,request.state.mode,request.state.count,request.data,request.bytes);
                if(!error && video_final && state->video.description.kind==COMPAT_CONSOLE_VIDEO_SNAPSHOT){
                    const compat_console_io_state *s=&request.state;
                    const compat_console_video_description *d=&state->video.description;
                    if(s->mode<=state->revision || s->pointer_x!=-1 || s->pointer_y!=-1 ||
                       s->cursor_size<1 || s->cursor_size>100 || s->x<0 || s->y<0 ||
                       s->x>=s->width || s->y>=s->height || d->width!=(DWORD)s->width || d->height!=(DWORD)s->height ||
                       s->left<0 || s->top<0 || s->left>s->right || s->top>s->bottom ||
                       s->right>=s->width || s->bottom>=s->height || state->video.published_serial!=s->mode)
                        return ERROR_INVALID_DATA;
                    const CHAR_INFO *cells=(void *)state->video.pixels;
                    state->first_glyph=cells[0].Char.UnicodeChar;
                    if(d->width>4 && d->height>2)state->edited=cells[2*d->width+4].Char.UnicodeChar;
                    if(d->height>10)state->hidden=cells[10*d->width].Char.UnicodeChar;
                    state->rows_written+=d->height;
                    state->screen=*s;state->revision=s->mode;
                    ++state->publication_ends;
                    free(state->video.pixels);state->video.pixels=NULL;
                }else if(!error && video_final && !state->physical){
                    const compat_console_native_frame *f=(void *)state->video.pixels;
                    const compat_console_video_description *d=&state->video.description;
                    const CHAR_INFO *row=(const void *)(f+1);
                    if(d->width!=f->state.right-f->state.left+1 || d->height!=f->state.bottom-f->state.top+1 ||
                       d->stride!=4*d->width || d->depth!=32 || f->state.mode)return ERROR_INVALID_DATA;
                    for(unsigned y=0;y<d->height;++y)if(f->rows[y/32] & (1u<<(y%32))){
                        if(!y)state->first_glyph=row->Char.UnicodeChar;
                        ++state->rows_written;row+=d->width;
                    }
                    if((const BYTE *)row!=state->video.pixels+d->bytes)return ERROR_INVALID_DATA;
                    state->changes+=d->bytes>sizeof *f;
                    ++state->frames;state->screen=f->state;
                    state->revision=state->video.published_serial;
                }
            }
            else if(request.operation!=COMPAT_CONSOLE_IO_BARRIER && request.operation!=COMPAT_CONSOLE_IO_PRESENT_BARRIER && !(state->physical && request.operation==COMPAT_CONSOLE_IO_SET_MODE) &&
                !(state->physical && request.operation==COMPAT_CONSOLE_IO_ATTRIBUTE))
                return ERROR_INVALID_FUNCTION;
            reply.result=error==0;reply.error=error;
        }
        if(state->mode==17 || state->mode==18) {
            reply.bytes=sizeof("handoff");
            memcpy(reply.data,"handoff",sizeof("handoff"));
        }
        if(state->mode==1)++reply.generation;
        if(state->mode==2)++reply.version;
        if(state->mode==3)reply.error=ERROR_ACCESS_DENIED;
        if(state->mode==4) {
            transfer(state->pipe,TRUE,&reply,8);break;
        }
        if(video_part && !video_final) {
            if(!reply.result)return ERROR_INVALID_DATA;
            continue;
        }
        if(!transfer(state->pipe,TRUE,&reply,COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES))break;
        if(reply.bytes && !transfer(state->pipe,TRUE,reply.data,reply.bytes))break;
        if((request.operation==COMPAT_CONSOLE_IO_PUBLICATION_END || video_final) && !error)
            ReleaseSemaphore(state->publication_ack,1,NULL);
    }
    if(request.data)HeapFree(GetProcessHeap(),0,request.data);
    DisconnectNamedPipe(state->pipe);return 0;
}
/* Inject a captured Unicode page. The real pipe must preserve the same
 * CP936 bytes in the VM cell writes and the optional guest-font overlay. */
static void paired_cells(ntvwm_exe_presentation *endpoint,peer_state *peer)
{
    struct { ntvwm_exe_native_sample_t page; CHAR_INFO cells[22*8]; } v={0};
    v.page.info.dwSize=(COORD){22,8};
    v.page.info.srWindow=(SMALL_RECT){1,0,20,7};
    v.page.cursor.dwSize=25;
    const WORD lead=COMMON_LVB_LEADING_BYTE,trail=COMMON_LVB_TRAILING_BYTE;
    for(unsigned i=0;i<ARRAYSIZE(v.cells);++i)v.cells[i]=(CHAR_INFO){{L' '},7};
    for(int i=0;i<=20;i+=20){
        v.cells[i]=(CHAR_INFO){{0x4e2d},lead|1};
        v.cells[i+1]=(CHAR_INFO){{0x4e2d},trail|2};
    }
    v.cells[2]=(CHAR_INFO){{0x4e2d},lead|3};
    v.cells[3]=(CHAR_INFO){{0x4e2d},trail|4};
    v.cells[4]=(CHAR_INFO){{L'Z'},5};
    v.cells[5]=(CHAR_INFO){{0x4e2d},lead|6};
    v.cells[6]=(CHAR_INFO){{L'K'},7};
    v.cells[7]=(CHAR_INFO){{0x4e2d},trail|8};
    v.cells[8]=(CHAR_INFO){{0x2603},9};
    v.cells[9]=(CHAR_INFO){{0x4e2d},10};
    const BYTE expected[]={' ',0xd6,0xd0,'Z','?','K',' ','?','?'};
    compat_console_video_description d;
    BYTE *data=NULL;
    CHECK(!ntvwm_exe_text_frame_pack(&v.page.info,&v.page.cursor,v.cells,ARRAYSIZE(v.cells),
        &endpoint->handoff_font,&d,&data));
    if(!data)return;
    CHECK(!ntvwm_exe_commit_page(endpoint,&v.page,&d,data));
    HeapFree(GetProcessHeap(),0,data);
    const BYTE *frame=peer->video.pixels;
    CHECK(frame!=NULL);
    for(unsigned i=0;i<ARRAYSIZE(expected);i++){
        CHECK(peer->row[i].character==expected[i] && peer->row[i].attribute==i+2);
        if(frame)CHECK(frame[sizeof(compat_console_text_style)+2*i]==expected[i]);
    }
    CHECK(peer->row[19].character=='?');
    if(frame)CHECK(frame[sizeof(compat_console_text_style)+38]=='?');
}
static void run_case(unsigned mode)
{
    WCHAR name[120];HANDLE pipe=NULL,client=INVALID_HANDLE_VALUE,thread=NULL,stop=NULL,process=NULL;
    ntvwm_exe_presentation *endpoint=NULL;peer_state state={0};DWORD error,exit_code=0;
    compat_console_io_request request={0};compat_console_io_reply reply;
    BOOL paired=mode==27;
    UINT codepage=mode==24 || paired ? 936 : mode==23 ? 850 : 437;
    BOOL physical=mode>=22,resize_font=mode==26;
    if(physical)mode=mode>=25?13:11;
    swprintf_s(name,120,L"\\\\.\\pipe\\ntvwm-presentation-test-%lu-%u",GetCurrentProcessId(),mode);
    pipe=CreateNamedPipeW(name,PIPE_ACCESS_DUPLEX|FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_BYTE|PIPE_READMODE_BYTE|PIPE_WAIT|PIPE_REJECT_REMOTE_CLIENTS,1,65536,65536,0,NULL);
    CHECK(pipe!=INVALID_HANDLE_VALUE);if(pipe==INVALID_HANDLE_VALUE)return;
    client=CreateFileW(name,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,NULL);
    CHECK(client!=INVALID_HANDLE_VALUE);if(client==INVALID_HANDLE_VALUE)goto done;
    CHECK(ConnectNamedPipe(pipe,NULL) || GetLastError()==ERROR_PIPE_CONNECTED);
    stop=CreateEventW(NULL,TRUE,mode==5,NULL);CHECK(stop!=NULL);if(!stop)goto done;
    state.pipe=pipe;state.mode=mode;state.physical=physical;state.codepage=codepage;
    state.publication_ack=CreateSemaphoreW(NULL,0,64,NULL);
    CHECK(state.publication_ack!=NULL);if(!state.publication_ack)goto done;
    state.screen.width=20;state.screen.height=8;state.screen.right=19;state.screen.bottom=7;
    state.screen.x=4;state.screen.y=2;state.screen.attribute=7;
    if(mode==6) {
        state.screen.width=120;state.screen.height=9001;
        state.screen.right=119;state.screen.bottom=29;
    }
    thread=CreateThread(NULL,0,peer,&state,0,NULL);CHECK(thread!=NULL);if(!thread)goto done;
    CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
        &process,SYNCHRONIZE,FALSE,0));
    CHECK(ntvwm_exe_presentation_open(client,process,stop,17,&endpoint)==0);
    if(!endpoint)goto done;
    DWORD rejected_count=0;
    if(mode==17) {
        request.operation=COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A;request.state.count=COMPAT_CONSOLE_IO_TITLE_BYTES;
        error=ntvwm_exe_presentation_exchange(endpoint,&request,&reply);
        CHECK(!error);
        if(!error)CHECK(reply.bytes==sizeof("handoff") && !memcmp(reply.data,"handoff",sizeof("handoff")));
        goto done;
    }
    if(mode==18) {
        CHECK(ntvwm_exe_presentation_input(endpoint,process,&rejected_count)==ERROR_INVALID_DATA && !rejected_count);
        CHECK(ntvwm_exe_presentation_input(endpoint,process,&rejected_count)==ERROR_INVALID_DATA && !rejected_count);
        goto done;
    }
    if(mode==7 || mode==8 || mode==19) {
        HANDLE input=CreateFileW(L"CONIN$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        INPUT_RECORD records[4];DWORD accepted=99,count=0,original_mode=0;
        CHECK(input!=INVALID_HANDLE_VALUE);
        if(input!=INVALID_HANDLE_VALUE) {
            CHECK(GetConsoleMode(input,&original_mode));
            CHECK(SetConsoleMode(input,ENABLE_MOUSE_INPUT|ENABLE_EXTENDED_FLAGS));
            CHECK(FlushConsoleInputBuffer(input));
            error=ntvwm_exe_presentation_input(endpoint,input,&accepted);
            CHECK(error==(mode==8 ? ERROR_INVALID_DATA : ERROR_SUCCESS));
            CHECK(accepted==(mode==8 ? 0u : 3u));
            CHECK(PeekConsoleInputW(input,records,4,&count));
            fprintf(log_file,"input case=%u accepted=%lu queued=%lu\n",mode,accepted,count);
            for(DWORD index=0;index<count;++index)
                fprintf(log_file,"input record=%lu type=%u flags=%lu\n",index,records[index].EventType,
                    records[index].EventType==MOUSE_EVENT ? records[index].Event.MouseEvent.dwEventFlags : 0);
            CHECK(count==(mode==8 ? 0u : 3u));
            if(mode==19 && count==3) {
                ntvwm_exe_capture capture={0};CHECK(!ntvwm_exe_capture_begin(&capture));
                CHECK(records[0].EventType==MOUSE_EVENT && records[0].Event.MouseEvent.dwEventFlags==MOUSE_MOVED);
                CHECK(records[0].Event.MouseEvent.dwMousePosition.X==capture.info.srWindow.Right &&
                    records[0].Event.MouseEvent.dwMousePosition.Y==capture.info.srWindow.Bottom);
                CHECK(!records[0].Event.MouseEvent.dwButtonState);
                CHECK(records[1].Event.MouseEvent.dwButtonState==FROM_LEFT_1ST_BUTTON_PRESSED &&
                    records[1].Event.MouseEvent.dwControlKeyState==SHIFT_PRESSED);
                CHECK(records[2].EventType==MOUSE_EVENT && !records[2].Event.MouseEvent.dwButtonState);
                ntvwm_exe_capture_end(&capture);
            }
            if(mode==7 && count==3) {
                CHECK(records[0].EventType==KEY_EVENT && records[0].Event.KeyEvent.bKeyDown &&
                    records[0].Event.KeyEvent.uChar.UnicodeChar=='a');
                CHECK(records[1].EventType==KEY_EVENT && !records[1].Event.KeyEvent.bKeyDown);
                CHECK(records[2].EventType==MOUSE_EVENT && !records[2].Event.MouseEvent.dwButtonState &&
                    records[2].Event.MouseEvent.dwMousePosition.X==3 && records[2].Event.MouseEvent.dwMousePosition.Y==2);
            }
            if(mode==8)CHECK(ntvwm_exe_presentation_input(endpoint,input,&accepted)==ERROR_INVALID_DATA && !accepted);
            CHECK(FlushConsoleInputBuffer(input));CHECK(SetConsoleMode(input,original_mode));
            CloseHandle(input);
        }
        goto done;
    }
    if(mode>=9 && mode!=17 && mode!=18 && mode!=19) {
        HANDLE buffer=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
        CONSOLE_SCREEN_BUFFER_INFO before,after;COORD origin={0,0};WCHAR cell=0;DWORD count;
        CHECK(buffer!=INVALID_HANDLE_VALUE);
        if(buffer!=INVALID_HANDLE_VALUE) {
            CHECK(GetConsoleScreenBufferInfo(buffer,&before));
            CHECK(WriteConsoleOutputCharacterW(buffer,L"Z",1,origin,&count) && count==1);
            error=ntvwm_exe_presentation_begin(endpoint,buffer);
            CHECK(error==(DWORD)(mode==10 ? ERROR_RETRY : mode==12 || mode==14 || mode==15 ? ERROR_INVALID_DATA : ERROR_SUCCESS));
            CHECK(GetConsoleScreenBufferInfo(buffer,&after));
            CHECK(ReadConsoleOutputCharacterW(buffer,&cell,1,origin,&count) && count==1);
            if(mode==9 || mode==11 || mode==13 || mode==16 || mode==20 || mode==21) {
                char title[COMPAT_CONSOLE_IO_TITLE_BYTES];
                COORD last={19,7};
                CHECK(GetConsoleTitleA(title,sizeof(title)) && !strcmp(title,"handoff title"));
                CHECK(cell=='A' && after.dwSize.X==20 && after.dwSize.Y==8);
                CHECK(after.dwCursorPosition.X==4 && after.dwCursorPosition.Y==2);
                CHECK(ReadConsoleOutputCharacterW(buffer,&cell,1,last,&count) && count==1 && cell=='H');
                if(mode!=20) {
                    CHECK(WriteConsoleW(buffer,L"N",1,&count,NULL) && count==1);
                    CHECK(ReadConsoleOutputCharacterW(buffer,&cell,1,after.dwCursorPosition,&count) && cell=='N');
                }
            } else CHECK(cell=='Z' && before.dwSize.X==after.dwSize.X && before.dwSize.Y==after.dwSize.Y);
            if(mode==9) {
                CONSOLE_SCREEN_BUFFER_INFOEX history={sizeof(history)};
                CONSOLE_CURSOR_INFO cursor={25,TRUE};
                COORD tail={19,39},page={0,7};
                unsigned repeat;
                CHECK(GetConsoleScreenBufferInfoEx(buffer,&history));
                history.dwSize.Y=40;history.srWindow.Top=10;history.srWindow.Bottom=17;
                history.dwCursorPosition.Y=12;
                CHECK(ntvwm_exe_screen_apply(buffer,&history,&cursor)==0);
                CHECK(WriteConsoleOutputCharacterW(buffer,L"P",1,origin,&count) && count==1);
                CHECK(WriteConsoleOutputCharacterW(buffer,L"T",1,tail,&count) && count==1);
                for(repeat=0;repeat<2;++repeat) {
                    CHECK(ntvwm_exe_presentation_begin(endpoint,buffer)==0);
                    CHECK(GetConsoleScreenBufferInfo(buffer,&after));
                    CHECK(after.dwSize.X==20 && after.dwSize.Y==8 &&
                        after.srWindow.Top==0 && after.srWindow.Bottom==7 &&
                        after.dwCursorPosition.X==4 && after.dwCursorPosition.Y==2);
                    CHECK(ReadConsoleOutputCharacterW(buffer,&cell,1,origin,&count) && count==1 && cell=='A');
                    CHECK(ReadConsoleOutputCharacterW(buffer,&cell,1,tail,&count) && count==0);
                    CHECK(ReadConsoleOutputCharacterW(buffer,&cell,1,page,&count) && count==1 && cell=='H');
                }
            }
            if(mode==20) {
                CONSOLE_SCREEN_BUFFER_INFOEX history={sizeof(history)};
                CONSOLE_CURSOR_INFO cursor={25,TRUE};
                COORD first={0,0},second={0,1},shifted={0,2},last={0,7};
                WCHAR value=0;
                CHECK(GetConsoleScreenBufferInfoEx(buffer,&history));
                history.dwSize.Y=40;history.srWindow.Top=0;history.srWindow.Bottom=7;
                CHECK(ntvwm_exe_screen_apply(buffer,&history,&cursor)==0);
                InterlockedExchange(&state.page_shift,2);
                CHECK(ntvwm_exe_presentation_begin(endpoint,buffer)==0);
                CHECK(GetConsoleScreenBufferInfo(buffer,&after));
                CHECK(after.dwSize.Y==8 && after.srWindow.Top==0 &&
                    after.dwCursorPosition.Y==2);
                CHECK(ReadConsoleOutputCharacterW(buffer,&value,1,first,&count) && value=='C');
                CHECK(ReadConsoleOutputCharacterW(buffer,&value,1,second,&count) && value=='D');
                CHECK(ReadConsoleOutputCharacterW(buffer,&value,1,shifted,&count) && value=='E');
                CHECK(ReadConsoleOutputCharacterW(buffer,&value,1,last,&count) && value=='J');
            }
            if(mode==11 || mode==13 || mode==16 || mode==21) {
                HANDLE original=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
                    FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
                CHECK(original!=INVALID_HANDLE_VALUE);
                if(original!=INVALID_HANDLE_VALUE) {
                    if(mode==16) {
                        INPUT_RECORD keys[2*COMPAT_CONSOLE_IO_INPUT_CAPACITY+3]={0};DWORD i,written;
                        HANDLE input=GetStdHandle(STD_INPUT_HANDLE);
                        CHECK(FlushConsoleInputBuffer(input));
                        for(i=0;i<ARRAYSIZE(keys);++i) {
                            keys[i].EventType=KEY_EVENT;keys[i].Event.KeyEvent.bKeyDown=TRUE;
                            keys[i].Event.KeyEvent.wRepeatCount=1;
                            keys[i].Event.KeyEvent.uChar.UnicodeChar=(WCHAR)(0x100+i);
                        }
                        CHECK(WriteConsoleInputW(input,keys,ARRAYSIZE(keys),&written) && written==ARRAYSIZE(keys));
                    }
                    CHECK(SetConsoleActiveScreenBuffer(buffer));
                    if(paired)paired_cells(endpoint,&state);
                    if(resize_font) {
                        SMALL_RECT taller={0,0,19,15};
                        CHECK(!ntvwm_exe_presentation_flush(endpoint));
                        CHECK(state.video.published_serial==1 && state.region_height==8);
                        CHECK(SetConsoleScreenBufferSize(buffer,(COORD){20,16}));
                        CHECK(SetConsoleWindowInfo(buffer,TRUE,&taller));
                    }
                    if(physical && mode==11) {
                        unsigned packs=pack_count;
                        SMALL_RECT viewport={0,8,19,15};
                        CHECK(SetConsoleScreenBufferSize(buffer,(COORD){20,16}));
                        CHECK(SetConsoleWindowInfo(buffer,TRUE,&viewport));
                        if(codepage==850)CHECK(WriteConsoleOutputCharacterW(buffer,L"\x00f8",1,(COORD){0,8},&count) && count==1);
                        if(codepage==936)CHECK(WriteConsoleOutputCharacterW(buffer,L"\x2502",1,(COORD){0,8},&count) && count==1);
                        CHECK(!ntvwm_exe_presentation_flush(endpoint));
                        CHECK(pack_count==packs);
                        if(codepage==850) {
                            fprintf(log_file,"CP850 o-slash glyph=%04x expected=009b\n",state.first_glyph);
                            CHECK(state.first_glyph==0x9b);
                        }
                        if(codepage==936)CHECK(state.first_glyph==L'?');
                        CHECK(!state.screen.cursor_visible && state.cell_writes>0);
                        CHECK(GetConsoleScreenBufferInfo(buffer,&after));
                        CHECK(after.dwCursorPosition.X==5 && after.dwCursorPosition.Y==2);
                        viewport.Top=0;viewport.Bottom=7;
                        CHECK(SetConsoleWindowInfo(buffer,TRUE,&viewport));
                        CHECK(!ntvwm_exe_presentation_flush(endpoint));
                        CHECK(state.screen.cursor_visible && state.screen.x==5 && state.screen.y==2);
                        CHECK(state.region_prepared && state.region_width==20 && state.region_height==8);
                        viewport.Bottom=9;
                        CHECK(SetConsoleWindowInfo(buffer,TRUE,&viewport));
                        CHECK(!ntvwm_exe_presentation_flush(endpoint));
                        CHECK(state.region_width==20 && state.region_height==10);
                        CHECK(!state.video.published_serial);
                    }
                    if(mode==11 && !physical) {
                        unsigned writes;
                        /* Real begin enables the production publisher. Wait
                         * for this frame's ACK, not an old screen. */
                        CHECK(SetConsoleScreenBufferSize(buffer,(COORD){20,16}));
                        CHECK(!ntvwm_exe_presentation_capture(endpoint));
                        CHECK(WaitForSingleObject(state.publication_ack,5000)==WAIT_OBJECT_0);
                        CHECK(!state.publication_begins && !state.cell_writes && state.frames==1);
                        CHECK(state.rows_written==8 && state.screen.attribute==after.wAttributes);
                        writes=state.changes;
                        CHECK(WriteConsoleOutputCharacterW(buffer,L"\x2603",1,origin,&count) && count==1);
                        CHECK(!ntvwm_exe_presentation_capture(endpoint));
                        CHECK(WaitForSingleObject(state.publication_ack,5000)==WAIT_OBJECT_0);
                        CHECK(state.changes>writes);
                        CHECK(state.first_glyph==0x2603);
                        /* Distinct Unicode survives without a parallel OEM frame. */
                        writes=state.changes;
                        CHECK(WriteConsoleOutputCharacterW(buffer,L"\x2604",1,origin,&count) && count==1);
                        CHECK(!ntvwm_exe_presentation_capture(endpoint));
                        CHECK(WaitForSingleObject(state.publication_ack,5000)==WAIT_OBJECT_0);
                        CHECK(state.changes>writes);
                        CHECK(state.first_glyph==0x2604);
                        CHECK(!ntvwm_exe_presentation_capture(endpoint));
                        CHECK(WaitForSingleObject(state.publication_ack,80)==WAIT_TIMEOUT);
                        CHECK(WriteConsoleOutputCharacterW(buffer,L"H",1,(COORD){0,10},&count) && count==1);
                        CHECK(!ntvwm_exe_presentation_capture(endpoint));
                        CHECK(WaitForSingleObject(state.publication_ack,80)==WAIT_TIMEOUT);
                        CHECK(SetConsoleTitleW(L"Changed capture title"));
                        CHECK(!ntvwm_exe_presentation_capture(endpoint));
                        CHECK(WaitForSingleObject(state.publication_ack,5000)==WAIT_OBJECT_0);
                        CHECK(SetConsoleCursorPosition(buffer,(COORD){3,4}));
                        CHECK(!ntvwm_exe_presentation_capture(endpoint));
                        /* End must drain this pending cursor before barrier,
                         * without waiting under the transport lock. */
                    }
                    if(mode==21) {
                        /* A rejected title is a rejected publication, not a
                         * successful frame with a missing optional caption. */
                        CHECK(!ntvwm_exe_presentation_capture(endpoint));
                        CHECK(ntvwm_exe_presentation_end(endpoint)==ERROR_NOT_READY);
                    } else CHECK(ntvwm_exe_presentation_end(endpoint)==0);
                    if(mode==11 && !physical)CHECK(state.screen.x==3 && state.screen.y==4);
                    if(mode==16) {
                        DWORD remaining=MAXDWORD;
                        CHECK(GetNumberOfConsoleInputEvents(GetStdHandle(STD_INPUT_HANDLE),&remaining) && !remaining);
                    }
                    CHECK(SetConsoleActiveScreenBuffer(original));CloseHandle(original);
                }
            }
            CloseHandle(buffer);
        }
        goto done;
    }
    /* Invalid and inactive replies must not write input or allow a replay. */
    error=ntvwm_exe_presentation_input(endpoint,process,&rejected_count);
    CHECK(!rejected_count);
    fprintf(log_file,"case=%u first_error=%lu\n",mode,(unsigned long)error);
    if(mode==0 || mode==6) {
        compat_console_video_description description={0};compat_console_text_style *style;
        BYTE *payload;
        CHECK(error==ERROR_NOT_READY);
        description.kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME;description.width=80;description.height=25;
        description.stride=160;description.bytes=sizeof(compat_console_text_style)+4000;
        payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,description.bytes);CHECK(payload!=NULL);
        if(!payload)goto done;
        style=(compat_console_text_style *)payload;style->font_height=14;
        memset(style->fonts,0x5a,sizeof(style->fonts));
        memset(payload+sizeof(*style),'A',4000);
        CHECK(ntvwm_exe_presentation_text(endpoint,&description,payload,description.bytes)==0);
        request.operation=COMPAT_CONSOLE_IO_BARRIER;
        CHECK(ntvwm_exe_presentation_exchange(endpoint,&request,&reply)==0);
        if(mode==6) {
            unsigned calls=state.calls;
            /* Sampling decides whether to generate an update. Explicit
             * worker frame sends must never be filtered by the transport. */
            CHECK(ntvwm_exe_presentation_text(endpoint,&description,payload,description.bytes)==0);
            /* The complete 80x25 text frame is below the variable-record
             * 1 MiB limit: one begin plus one complete data record. */
            CHECK(state.calls==calls+2);
            CHECK(state.video.published_serial==2 && state.video.description.kind==COMPAT_CONSOLE_VIDEO_TEXT_FRAME);
            CHECK(state.video.pixels && state.video.pixels[sizeof(compat_console_text_style)]=='A' &&
                ((compat_console_text_style *)state.video.pixels)->fonts[0][0][0]==0x5a);
        }
        description.kind=COMPAT_CONSOLE_VIDEO_DIB;
        CHECK(ntvwm_exe_presentation_text(endpoint,&description,payload,description.bytes)==ERROR_INVALID_PARAMETER);
        description.kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME;
        CHECK(ntvwm_exe_presentation_text(endpoint,&description,payload,description.bytes-1)==ERROR_INVALID_PARAMETER);
        if(mode==6) {
            HANDLE original=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
                FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
            HANDLE buffer=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
                FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
            COORD size={80,25},position={3,2},origin={0,0};SMALL_RECT window={0,0,79,24};DWORD written;
            CONSOLE_CURSOR_INFO cursor={25,TRUE};
            CHECK(original!=INVALID_HANDLE_VALUE && buffer!=INVALID_HANDLE_VALUE);
            if(original!=INVALID_HANDLE_VALUE && buffer!=INVALID_HANDLE_VALUE) {
                CONSOLE_SCREEN_BUFFER_INFO info;COORD capacity;
                CHECK(GetConsoleScreenBufferInfo(buffer,&info));
                /* A narrow RDP desktop may permit only 53x14 at the current
                 * host font. This is a capture test, not a desktop resize. */
                size.X=min(size.X,info.dwMaximumWindowSize.X);
                size.Y=min(size.Y,info.dwMaximumWindowSize.Y);
                CHECK(size.X>position.X && size.Y>position.Y);
                window.Right=size.X-1;window.Bottom=size.Y-1;
                capacity.X=max(info.dwSize.X,size.X);capacity.Y=max(info.dwSize.Y,size.Y);
                CHECK(SetConsoleScreenBufferSize(buffer,capacity));
                CHECK(SetConsoleActiveScreenBuffer(buffer));
                {
                    BOOL ok=SetConsoleWindowInfo(buffer,TRUE,&window);
                    fprintf(log_file,"capture_window ok=%d error=%lu previous=%dx%d max=%dx%d\n",
                        ok,ok ? 0 : GetLastError(),info.dwSize.X,info.dwSize.Y,
                        info.dwMaximumWindowSize.X,info.dwMaximumWindowSize.Y);
                    CHECK(ok);
                }
                CHECK(SetConsoleScreenBufferSize(buffer,size));
                CHECK(WriteConsoleOutputCharacterW(buffer,L"Z",1,origin,&written) && written==1);
                CHECK(SetConsoleCursorPosition(buffer,position));
                CHECK(SetConsoleCursorInfo(buffer,&cursor));
                CHECK(SetConsoleActiveScreenBuffer(buffer));
                CHECK(ntvwm_exe_presentation_capture(endpoint)==0);
                {
                    unsigned calls=state.calls;
                    unsigned publications=state.frames;
                    unsigned writes=state.changes;
                    CHECK(writes==1 && state.rows_written==(unsigned)size.Y);
                    /* Count actual pack calls independently of pipe traffic. */
                    unsigned packs=pack_count;
                    LARGE_INTEGER start,end,frequency;
                    QueryPerformanceFrequency(&frequency);
                    QueryPerformanceCounter(&start);
                    for(unsigned i=0;i<8;i++)CHECK(!ntvwm_exe_presentation_capture(endpoint));
                    QueryPerformanceCounter(&end);
                    fprintf(log_file,"idle samples=8 packs=%u total_us=%lld\n",pack_count-packs,
                        (end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart);
                    CHECK(pack_count==packs);
                    CHECK(state.calls==calls);
                    CHECK(state.frames==publications);
                    CHECK(SetConsoleCursorPosition(buffer,(COORD){4,2}));
                    CHECK(!ntvwm_exe_presentation_capture(endpoint));
                    CHECK(pack_count==packs);
                    CHECK(state.frames==publications+1);
                    CHECK(state.calls==calls+2 && state.screen.x==4 && state.screen.cursor_size==25);
                    CHECK(state.changes==writes);
                    calls=state.calls;
                    CHECK(!ntvwm_exe_presentation_capture(endpoint));
                    CHECK(state.calls==calls);
                    CHECK(SetConsoleCursorPosition(buffer,position));
                    CHECK(!ntvwm_exe_presentation_capture(endpoint));
                    CHECK(state.changes==writes);
                    CHECK(WriteConsoleOutputCharacterW(buffer,L"Q",1,origin,&written) && written==1);
                    CHECK(WriteConsoleOutputCharacterW(buffer,L"P",1,(COORD){0,1},&written) && written==1);
                    CHECK(!ntvwm_exe_presentation_capture(endpoint));
                    CHECK(state.first_glyph=='Q');
                    CHECK(state.changes==writes+1 && state.rows_written==(unsigned)size.Y+2);
                    writes=state.changes;
                    calls=state.calls;
                    CHECK(!ntvwm_exe_presentation_capture(endpoint));
                    CHECK(state.calls==calls);
                    CHECK(state.changes==writes);
                    CHECK(WriteConsoleOutputCharacterW(buffer,L"Z",1,origin,&written) && written==1);
                    CHECK(WriteConsoleOutputCharacterW(buffer,L"T",1,(COORD){0,2},&written) && written==1);
                    CHECK(!ntvwm_exe_presentation_capture(endpoint));
                    CHECK(state.changes==writes+1 && state.rows_written==(unsigned)size.Y+4);
                    CHECK(((compat_console_native_frame *)state.video.pixels)->rows[0]==5);
                }
                {
                    unsigned calls=state.calls,publications=state.frames;
                    CHECK(state.revision==7 && state.first_glyph=='Z');
                    capture_attempts=0;capture_retries=8;
                    CHECK(ntvwm_exe_presentation_flush(endpoint)==ERROR_RETRY);
                    CHECK(capture_attempts==8 && !capture_retries);
                    CHECK(state.calls==calls && state.frames==publications);
                    capture_attempts=0;capture_error=ERROR_ACCESS_DENIED;
                    CHECK(ntvwm_exe_presentation_flush(endpoint)==ERROR_ACCESS_DENIED);
                    CHECK(capture_attempts==1 && state.calls==calls);
                    capture_error=0;capture_attempts=0;capture_retries=7;
                    CHECK(WriteConsoleOutputCharacterW(buffer,L"R",1,origin,&written) && written==1);
                    CHECK(!ntvwm_exe_presentation_flush(endpoint));
                    CHECK(capture_attempts==8 && !capture_retries);
                    CHECK(state.frames==publications+1);
                    CHECK(!state.publication_ends && !state.cell_writes);
                    CHECK(state.first_glyph=='R');
                }
                CHECK(SetConsoleActiveScreenBuffer(original));
            }
            if(buffer!=INVALID_HANDLE_VALUE)CloseHandle(buffer);
            if(original!=INVALID_HANDLE_VALUE)CloseHandle(original);
        }
        HeapFree(GetProcessHeap(),0,payload);
    } else {
        CHECK(error==(DWORD)(mode==4 ? ERROR_PIPE_NOT_CONNECTED : mode==5 ? ERROR_OPERATION_ABORTED : ERROR_INVALID_DATA));
        /* Framing/cancellation failure cannot reuse a desynchronized stream. */
        CHECK(ntvwm_exe_presentation_input(endpoint,process,&rejected_count)==error && !rejected_count);
    }
done:
    ntvwm_exe_presentation_close(endpoint);
    if(client!=INVALID_HANDLE_VALUE)CloseHandle(client);
    if(thread) {
        DWORD wait=WaitForSingleObject(thread,3000);
        if(wait!=WAIT_OBJECT_0) {
            CancelSynchronousIo(thread);wait=WaitForSingleObject(thread,3000);
        }
        CHECK(wait==WAIT_OBJECT_0);
        /* Do not unwind stack storage while a failed peer still owns it. */
        if(wait!=WAIT_OBJECT_0)ExitProcess(3);
        CHECK(GetExitCodeThread(thread,&exit_code) && exit_code==0);
        CloseHandle(thread);
    }
    if(state.publication_ack)CloseHandle(state.publication_ack);
    fprintf(log_file,"mode=%u calls=%u\n",mode,state.calls);
    if(mode==0 || mode==6) {
        /* One rejected barrier, VIDEO_BEGIN, one variable-length VIDEO_DATA,
         * then the successful explicit barrier. No implicit ownership call. */
        CHECK(mode==6 ? state.calls>8u : state.calls==4u);
        if(mode==6)CHECK(state.screen.width<=80 && state.screen.height<=25 &&
            state.screen.right<state.screen.width && state.screen.bottom<state.screen.height);
        if(mode==6)CHECK(state.titles==1);
        if(mode==0)CHECK(state.video.published_serial==1u && state.video.description.kind==COMPAT_CONSOLE_VIDEO_TEXT_FRAME);
        if(mode==0)CHECK(state.video.pixels && state.video.pixels[sizeof(compat_console_text_style)]=='A');
        if(mode==6 && state.video.pixels) {
            CHECK(state.video.description.kind==COMPAT_CONSOLE_VIDEO_NATIVE && state.video.published_serial==8);
            CHECK(state.revision==8 && state.first_glyph=='R');
            CHECK(state.screen.x==3 && state.screen.y==2 && state.screen.cursor_visible);

        }
    } else if(mode>=17 && mode!=20 && mode!=21)CHECK(state.calls==1);
    /* v37 carries screen and cursor in BEGIN/END. Malformed geometry or
     * cursor stops at BEGIN, while late failures still read cells, title and style. */
    else if(mode==10 || mode==14 || mode==15)CHECK(state.calls==5u);
    else CHECK(mode==11 || mode>=13 ? state.calls>=6u :
        state.calls==(mode==5 ? 0u : mode==12 ? 2u : mode==9 ? 15u : 1u));
    if((mode>=9 && mode<=16) || mode==20 || mode==21)CHECK(state.snapshot_begins==state.snapshot_ends &&
        state.snapshot_begins==(mode==9 ? 3u : mode==20 ? 2u : 1u));
    /* Peer rejects the retired activation opcode before dispatch above;
     * final paint/input/barrier assertions retain the actual data contract. */
    if(mode==16) {
        DWORD i;CHECK(state.returned_count==ARRAYSIZE(state.returned));
        for(i=0;i<state.returned_count;++i)
            CHECK(state.returned[i].type==KEY_EVENT && state.returned[i].event.key.key_down==1 &&
                state.returned[i].event.key.repeat==1 && state.returned[i].event.key.character==0x100+i);
    }
    if(mode==11 && !physical)CHECK(state.frames==5 && state.revision==6 && state.barrier==6 && state.edited=='N' &&
        state.hidden=='H' && !state.cell_writes && state.publication_begins==1 && state.publication_ends==1);
    if(mode==13 && !physical)CHECK(state.revision==1 && state.barrier==1 && !state.video.pixels && state.video.description.palette[1]==0x123456);
    if(mode==13 && physical) {
        if(resize_font)CHECK(state.region_height==16 && state.publication_ends==2 && !state.barrier);
        CHECK(state.video.published_serial==(paired?2u:1u) && state.video.pixels);
        if(state.video.pixels) {
            const compat_console_text_style *style=(const compat_console_text_style *)state.video.pixels;
            CHECK(style->font_height==16 && style->fonts[0][0][0]==0xa5 &&
                style->fonts[1][255][31]==0xa5 && state.video.description.palette[1]==0x123456);
        }
    }
    compat_console_frontend_video_dispose(&state.video);
    if(stop)CloseHandle(stop);
    if(process)CloseHandle(process);
    CloseHandle(pipe);
}
int wmain(int argc,WCHAR **argv)
{
    unsigned mode;BOOL capture_only;
    if((argc!=2 && argc!=3) || _wfopen_s(&log_file,argv[1],L"wx"))return 2;
    setvbuf(log_file,NULL,_IONBF,0);
    capture_only=argc==3 && !wcscmp(argv[2],L"--capture-only");
    if(!capture_only) {
    {
        compat_console_io_input wire={0},saved;INPUT_RECORD record;
        compat_console_frame_mouse_input frame;
        wire.type=COMPAT_CONSOLE_INPUT_FRAME_MOUSE;wire.event.frame.action=COMPAT_CONSOLE_MOUSE_MOVE;
        wire.event.frame.width=640;wire.event.frame.height=400;wire.event.frame.control=SHIFT_PRESSED|LEFT_ALT_PRESSED;
        wire.event.frame.dx=INT_MIN;wire.event.frame.dy=INT_MAX;wire.event.frame.buttons=3;saved=wire;
        CHECK(compat_console_ntcon_worker_decode_input(&wire,&record));
        memcpy(&frame,&record.Event,sizeof(frame));
        CHECK(record.EventType==COMPAT_CONSOLE_INPUT_FRAME_MOUSE && frame.dx==INT_MIN &&
            frame.dy==INT_MAX && frame.width==640 && frame.height==400 &&
            frame.buttons==3 && frame.control==wire.event.frame.control);
        wire.event.frame.height=0;CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
        wire=saved;wire.event.frame.control=0x200;CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
        wire=saved;wire.event.frame.width=0;CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
        wire=saved;wire.reserved=1;CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
        wire=saved;wire.event.frame.action=CONSOLE_MOUSE_ENTER;CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
        wire.event.frame.dx=wire.event.frame.dy=wire.event.frame.buttons=0;CHECK(compat_console_ntcon_worker_decode_input(&wire,&record));
        wire.event.frame.action=CONSOLE_MOUSE_LEAVE;CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
        wire.event.frame.width=wire.event.frame.height=0;CHECK(compat_console_ntcon_worker_decode_input(&wire,&record));
        wire.type=0x8002;CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
        wire=(compat_console_io_input){.type=KEY_EVENT,.event.key={1,USHRT_MAX,USHRT_MAX,USHRT_MAX,USHRT_MAX,MAXDWORD}};
        CHECK(compat_console_ntcon_worker_decode_input(&wire,&record) && record.Event.KeyEvent.wRepeatCount==USHRT_MAX &&
            record.Event.KeyEvent.wVirtualKeyCode==USHRT_MAX && record.Event.KeyEvent.wVirtualScanCode==USHRT_MAX &&
            record.Event.KeyEvent.uChar.UnicodeChar==USHRT_MAX && record.Event.KeyEvent.dwControlKeyState==MAXDWORD);
        wire.event.key.key_down=2;CHECK(!compat_console_ntcon_worker_decode_input(&wire,&record));
        wire=(compat_console_io_input){.type=MOUSE_EVENT,.event.mouse={SHRT_MIN,SHRT_MAX,3,RIGHT_CTRL_PRESSED,MOUSE_MOVED}};
        CHECK(compat_console_ntcon_worker_decode_input(&wire,&record) && record.Event.MouseEvent.dwMousePosition.X==SHRT_MIN &&
            record.Event.MouseEvent.dwMousePosition.Y==SHRT_MAX && record.Event.MouseEvent.dwButtonState==3 &&
            record.Event.MouseEvent.dwControlKeyState==RIGHT_CTRL_PRESSED && record.Event.MouseEvent.dwEventFlags==MOUSE_MOVED);
    }
    {
        compat_console_ntcon_worker_client client={0};DWORD flags;
        HANDLE borrowed=CreateEventW(NULL,TRUE,FALSE,NULL),event;
        CHECK(borrowed!=NULL);
        CHECK(compat_console_ntcon_worker_client_init(&client,NULL,GetCurrentProcess(),NULL,1)==ERROR_INVALID_PARAMETER);
        CHECK(!client.event);
        CHECK(!compat_console_ntcon_worker_client_init(&client,borrowed,GetCurrentProcess(),borrowed,17));
        event=client.event;
        CHECK(event && client.pipe==borrowed && client.cancel==borrowed && client.generation==17);
        compat_console_ntcon_worker_client_dispose(&client);
        CHECK(!client.event && !client.pipe && !client.peer && !client.cancel);
        CHECK(!GetHandleInformation(event,&flags) && GetLastError()==ERROR_INVALID_HANDLE);
        CHECK(GetHandleInformation(borrowed,&flags));
        compat_console_ntcon_worker_client_dispose(&client);
        CHECK(GetHandleInformation(borrowed,&flags));
        CloseHandle(borrowed);
    }
    }
    if(capture_only) {
        /* Background verification has no inherited terminal Console. The
         * capture contract needs a private real buffer, not a mocked screen. */
        if(!GetConsoleWindow()) {
            /* ConPTY has Console handles but no HWND; detach it before
             * allocating the isolated buffer used by this observer. */
            CHECK(FreeConsole());
            CHECK(AllocConsole());
            ShowWindow(GetConsoleWindow(),SW_HIDE);
        }
        /* Keep the idle-sample contract runnable without unrelated input
         * geometry cases. It still uses the production named-pipe peer and
         * a real Console screen buffer. */
        run_case(6);
    } else if(argc==3) {
        HANDLE input;
        /* Run on an observer-owned private desktop. A real, otherwise empty
         * Console is required: the production member guard must not be mocked. */
        if(!wcscmp(argv[2],L"--title-not-ready")) {
            /* Keep S14's rejected-publication witness independent from the
             * historical multi-mode geometry fixture. */
            run_case(21);
        } else if(wcscmp(argv[2],L"--input-return"))return 2;
        else {
        CHECK(FreeConsole());CHECK(AllocConsole());
        ShowWindow(GetConsoleWindow(),SW_HIDE);
        /* AllocConsole can retain inherited STARTF_USESTDHANDLES values. */
        input=CreateFileW(L"CONIN$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        CHECK(input!=INVALID_HANDLE_VALUE);
        CHECK(SetStdHandle(STD_INPUT_HANDLE,input));
        run_case(16);
        if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);
        }
    } else {
        /* The geometry cases generate asynchronous WINDOW_BUFFER_SIZE_EVENTs.
         * Verify exact injected-input order before changing Console geometry;
         * do not weaken the queue-count assertions or wait out the event. */
        run_case(7);run_case(8);run_case(19);
        for(mode=0;mode<=27;++mode)
            if(mode!=7 && mode!=8 && mode!=16 && mode!=19)run_case(mode);
    }
    fprintf(log_file,"NTVWM-PRESENTATION checks=%u failures=%u named-pipe=yes production-activation=no\n",checks,failures);
    fclose(log_file);return failures ? 1 : 0;
}
