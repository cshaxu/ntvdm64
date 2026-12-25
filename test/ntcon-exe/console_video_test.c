#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "session_fixture.h"
#define NTCON_EXE_TEST_REQUIRE(x) do { if (!(x)) {printf("FAIL line=%d\n",__LINE__);return 1;} } while(0)

static DWORD ntcon_exe_test_dispatch_frame(ntcon_exe_frontend_session *owner, compat_console_io_request *request,
    compat_console_io_reply *reply, DWORD operation, DWORD serial)
{
    request->operation=operation;
    request->state.mode=serial;
    *reply=(compat_console_io_reply){.data=reply->data};
    if(!ntcon_exe_wire_shape(request))return ERROR_INVALID_DATA;
    frontend_base_result result={TRUE};
    reply->error=ntcon_exe_apply(owner,request,reply,&result);
    reply->result=!reply->error;
    return 0;
}

int main(void)
{
    ntcon_exe_frontend_session owner={0};
    DWORD pid;
    BOOL own=!GetConsoleProcessList(&pid,1);
    if(own){NTCON_EXE_TEST_REQUIRE(AllocConsole());ShowWindow(GetConsoleWindow(),SW_HIDE);}
    owner.grid.cells=calloc(1,sizeof *owner.grid.cells);
    NTCON_EXE_TEST_REQUIRE(owner.grid.cells);
    owner.grid.state=(compat_console_io_state){.width=1,.height=1,.cursor_size=25};
    owner.grid.view=(SMALL_RECT){0,0,0,0};
    owner.wake=CreateEventW(NULL,FALSE,FALSE,NULL);
    NTCON_EXE_TEST_REQUIRE(owner.wake && !kvm_base_publisher_initialize(&owner.publisher));
    compat_console_io_request request={0};
    compat_console_io_reply reply;
    BYTE request_data[64000],reply_data[COMPAT_CONSOLE_IO_TILE_BYTES];
    compat_console_video_description description={0};
    uint32_t offset,count;
    request.data=request_data;reply.data=reply_data;
    description.width=320; description.height=200; description.depth=8;
    description.stride=320; description.bytes=64000; description.palette[1]=0x00123456;
    memcpy(request.data,&description,sizeof(description)); request.bytes=sizeof(description);
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,1)==0 && reply.result);
    NTCON_EXE_TEST_REQUIRE(!owner.video.pixels && owner.video.pending);
    request.bytes=0;
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_DATA,1)==ERROR_INVALID_DATA);
    NTCON_EXE_TEST_REQUIRE(!owner.video.pixels && owner.video.pending);
    for(offset=0;offset<64000;offset+=count) {
        count=64000-offset; if(count>COMPAT_CONSOLE_IO_TILE_BYTES) count=COMPAT_CONSOLE_IO_TILE_BYTES;
        request.bytes=count; request.state.count=offset;
        memset(request.data,(int)(offset/COMPAT_CONSOLE_IO_TILE_BYTES+1),count);
        NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_DATA,1)==0 && reply.result);
        if(offset+count<64000) NTCON_EXE_TEST_REQUIRE(!owner.video.pixels);
    }
    NTCON_EXE_TEST_REQUIRE(owner.video.published_serial==1 && !owner.video.pending);
    NTCON_EXE_TEST_REQUIRE(owner.video.pixels[0]==1 && owner.video.pixels[63999]==4);
    NTCON_EXE_TEST_REQUIRE(owner.video.description.palette[1]==0x00123456);
    /* A different complete format must remain private until the last byte.
     * Width 9 exercises packed bits plus DWORD row padding, not width/8. */
    {
        compat_console_video_description mono={0};
        const BYTE packed[8]={0x80,0x80,0xa5,0x5a,0x55,0,0x33,0xcc};
        mono.width=9; mono.height=2; mono.depth=1;
        mono.stride=4; mono.bytes=8; mono.palette[1]=0x00ffffff;
        memcpy(request.data,&mono,sizeof(mono)); request.bytes=sizeof(mono);
        NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,2)==0 && reply.result);
        request.bytes=3; request.state.count=0;
        memcpy(request.data,packed,3);
        NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_DATA,2)==0 && reply.result);
        NTCON_EXE_TEST_REQUIRE(owner.video.description.depth==8 && owner.video.published_serial==1);
        request.bytes=5; request.state.count=3;
        memcpy(request.data,packed+3,5);
        NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_DATA,2)==0 && reply.result);
        NTCON_EXE_TEST_REQUIRE(owner.video.description.depth==1 && owner.video.description.stride==4);
        NTCON_EXE_TEST_REQUIRE(owner.video.published_serial==2 && !owner.video.pending);
        NTCON_EXE_TEST_REQUIRE(memcmp(owner.video.pixels,packed,sizeof(packed))==0);
        NTCON_EXE_TEST_REQUIRE(owner.video.description.palette[1]==0x00ffffff);

        /* TEXT must retire both the last complete frame and an unfinished
         * replacement. Late data must not resurrect either of them. */
        memcpy(request.data,&description,sizeof(description)); request.bytes=sizeof(description);
        NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,3)==0 && reply.result);
        request.bytes=1; request.state.count=0; request.data[0]=0x12;
        NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_DATA,3)==0 && reply.result);
        request.bytes=0;
        NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_TEXT,4)==0 && reply.result);
        NTCON_EXE_TEST_REQUIRE(!owner.video.pending && !owner.video.pixels && owner.video.published_serial==4);
        request.bytes=1; request.state.count=1;
        NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_DATA,3)==0 && !reply.result);
        NTCON_EXE_TEST_REQUIRE(reply.error==ERROR_INVALID_DATA && !owner.video.pending && !owner.video.pixels);
        compat_console_frontend_video_dispose(&owner.video);
    }
    /* Re-establish the first complete frame for the independent negative
     * sequence below; disposal also starts a fresh frame serial lifetime. */
    memcpy(request.data,&description,sizeof(description)); request.bytes=sizeof(description);
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,1)==0 && reply.result);
    for(offset=0;offset<64000;offset+=count) {
        count=64000-offset; if(count>COMPAT_CONSOLE_IO_TILE_BYTES) count=COMPAT_CONSOLE_IO_TILE_BYTES;
        request.bytes=count; request.state.count=offset;
        memset(request.data,(int)(offset/COMPAT_CONSOLE_IO_TILE_BYTES+1),count);
        NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_DATA,1)==0 && reply.result);
    }
    request.state.count=0;
    memcpy(request.data,&description,sizeof(description)); request.bytes=sizeof(description);
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,2)==0 && reply.result);
    NTCON_EXE_TEST_REQUIRE(owner.video.published_serial==1 && owner.video.pixels[0]==1);
    request.bytes=1; request.state.count=1;
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_DATA,2)==0 && !reply.result);
    NTCON_EXE_TEST_REQUIRE(reply.error==ERROR_INVALID_DATA && !owner.video.pending && owner.video.published_serial==1);
    request.bytes=0; request.state.count=0;
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_TEXT,3)==0 && reply.result);
    NTCON_EXE_TEST_REQUIRE(!owner.video.pixels && !owner.video.pending && owner.video.published_serial==3);
    request.bytes=1;
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_DATA,2)==0 && !reply.result);
    description.width=UINT32_MAX;
    memcpy(request.data,&description,sizeof(description)); request.bytes=sizeof(description);
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,4)==0 && !reply.result);
    description.width=320; description.stride=321;
    memcpy(request.data,&description,sizeof(description));
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,4)==0 && !reply.result);
    description.stride=320; description.palette[0]=0xff000000;
    memcpy(request.data,&description,sizeof(description));
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,4)==0 && !reply.result);
    description.palette[0]=0;
    memcpy(request.data,&description,sizeof(description));
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,3)==0 && !reply.result);
    request.bytes=sizeof(description)-1;
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,4)==ERROR_INVALID_DATA);
    request.bytes=sizeof(description);
    NTCON_EXE_TEST_REQUIRE(ntcon_exe_test_dispatch_frame(&owner,&request,&reply,COMPAT_CONSOLE_IO_VIDEO_BEGIN,4)==0 && reply.result);
    compat_console_frontend_video_dispose(&owner.video);
    NTCON_EXE_TEST_REQUIRE(!owner.video.pending && !owner.video.pixels);
    ntcon_exe_grid_dispose(&owner);kvm_base_publisher_dispose(&owner.publisher);CloseHandle(owner.wake);
    if(own)FreeConsole();
    puts("PASS production dispatcher: copied frame chunks, atomic publication, stale/text retirement, bounds and teardown; no Window rendering claim");
    return 0;
}
