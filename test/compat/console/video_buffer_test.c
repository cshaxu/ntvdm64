#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "video_fixture_interface.h"
#define COMPAT_CONSOLE_TEST_REQUIRE(x) do { if (!(x)) {printf("FAIL line=%d\n",__LINE__);return 1;} } while(0)

int main(void)
{
    compat_console_frontend_video video={0};
    compat_console_video_description description={0},configuration={0};
    struct {
        compat_console_text_style style;
        BYTE cells[6];
    } payload={0};
    BYTE *previous;
    payload.style.font_height=16;
    payload.style.cursor_visible=1;
    payload.style.cursor_height=2;
    payload.cells[0]='A';payload.cells[1]=7;
    payload.cells[2]=COMPAT_CONSOLE_TEXT_UNDERLINE;
    payload.cells[3]='B';payload.cells[4]=7;
    description.kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME;
    description.width=2;description.height=1;description.stride=6;
    description.bytes=sizeof(payload.style)+sizeof(payload.cells);
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_begin(&video,1,&description));
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_test_video_data(&video,1,0,&payload,1));
    COMPAT_CONSOLE_TEST_REQUIRE(!video.published_serial && !video.pixels);
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_test_video_data(&video,1,1,(BYTE *)&payload+1,description.bytes-1));
    previous=video.pixels;
    COMPAT_CONSOLE_TEST_REQUIRE(previous && video.published_serial==1 && !video.pending_validated);

    /* A complete, validated replacement remains private until its owner has
     * prepared the dependent grid. Neither partial nor complete staging can
     * retire the old renderer's borrowed storage. */
    payload.cells[0]='C';
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_begin(&video,2,&description));
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_frontend_video_commit_pending(&video)==ERROR_INVALID_STATE);
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_stage_data(&video,2,0,&payload,1));
    COMPAT_CONSOLE_TEST_REQUIRE(!video.pending_validated && video.pending && video.pixels==previous);
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_frontend_video_commit_pending(&video)==ERROR_INVALID_STATE);
    COMPAT_CONSOLE_TEST_REQUIRE(video.pixels==previous && video.published_serial==1);
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_stage_data(&video,2,1,(BYTE *)&payload+1,description.bytes-1));
    COMPAT_CONSOLE_TEST_REQUIRE(video.pending && video.pending_serial==2 && video.pending[sizeof(payload.style)]=='C');
    COMPAT_CONSOLE_TEST_REQUIRE(video.pending_validated && video.pixels==previous && video.published_serial==1);
    COMPAT_CONSOLE_TEST_REQUIRE(video.pixels[sizeof(payload.style)]=='A');
    compat_console_frontend_video_abort_pending(&video);
    COMPAT_CONSOLE_TEST_REQUIRE(!video.pending && !video.pending_validated && video.pixels==previous);
    COMPAT_CONSOLE_TEST_REQUIRE(video.serial==2 && video.published_serial==1);
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_frontend_video_begin(&video,2,&description)==ERROR_INVALID_DATA);

    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_begin(&video,3,&description));
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_stage_data(&video,3,0,&payload,description.bytes));
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_commit_pending(&video));
    COMPAT_CONSOLE_TEST_REQUIRE(video.pixels!=previous && video.published_serial==3 && !video.pending);
    COMPAT_CONSOLE_TEST_REQUIRE(video.pixels[sizeof(payload.style)]=='C' && !video.pending_validated);
    previous=video.pixels;

    /* Malformed optional styles invalidate staging, not the committed frame. */
    payload.cells[2]=0xff;
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_begin(&video,4,&description));
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_frontend_video_stage_data(&video,4,0,&payload,description.bytes)==ERROR_INVALID_DATA);
    COMPAT_CONSOLE_TEST_REQUIRE(!video.pending && !video.pending_validated && video.pixels==previous);
    COMPAT_CONSOLE_TEST_REQUIRE(video.published_serial==3 && video.serial==4);
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_frontend_video_commit_pending(&video)==ERROR_INVALID_STATE);

    configuration.kind=COMPAT_CONSOLE_VIDEO_TEXT_CONFIGURATION;
    configuration.bytes=sizeof(payload.style);
    configuration.palette[7]=0x00123456;
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_begin(&video,5,&configuration));
    payload.style.font_height=8;
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_stage_data(&video,5,0,&payload.style,sizeof(payload.style)));
    COMPAT_CONSOLE_TEST_REQUIRE(video.pending && video.pending_serial==5 && ((compat_console_text_style *)video.pending)->font_height==8);
    COMPAT_CONSOLE_TEST_REQUIRE(video.pending_description.palette[7]==0x00123456);
    COMPAT_CONSOLE_TEST_REQUIRE(!video.configuration_serial && video.pixels==previous && video.pending_validated);
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_commit_pending(&video));
    COMPAT_CONSOLE_TEST_REQUIRE(video.configuration_serial==5 && video.configuration.style.font_height==8);
    COMPAT_CONSOLE_TEST_REQUIRE(video.configuration.palette[7]==0x00123456 && video.pixels==previous);
    COMPAT_CONSOLE_TEST_REQUIRE(video.published_serial==3 && !video.pending && !video.pending_validated);

    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_begin(&video,6,&configuration));
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_stage_data(&video,6,0,&payload.style,1));
    compat_console_frontend_video_abort_pending(&video); /* EOF/cancel by the owner. */
    COMPAT_CONSOLE_TEST_REQUIRE(video.configuration_serial==5 && video.pixels==previous && video.serial==6);
    /* A restored pending transaction keeps its own serial, while a failed
     * publication advances the replay high-water mark. */
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_begin(&video,7,&configuration));
    video.serial=8;
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_test_video_data(&video,7,0,&payload.style,sizeof(payload.style)));
    COMPAT_CONSOLE_TEST_REQUIRE(video.serial==8 && video.configuration_serial==7 && !video.pending);
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_frontend_video_begin(&video,8,&configuration)==ERROR_INVALID_DATA);
    COMPAT_CONSOLE_TEST_REQUIRE(!compat_console_frontend_video_begin(&video,9,&configuration));
    payload.style.cursor_start=-33;
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_frontend_video_stage_data(&video,9,0,&payload.style,sizeof(payload.style))==ERROR_INVALID_DATA);
    COMPAT_CONSOLE_TEST_REQUIRE(!video.pending && compat_console_frontend_video_commit_pending(&video)==ERROR_INVALID_STATE);
    COMPAT_CONSOLE_TEST_REQUIRE(video.configuration_serial==7 && video.pixels==previous);
    COMPAT_CONSOLE_TEST_REQUIRE(compat_console_frontend_video_commit_pending(NULL)==ERROR_INVALID_STATE);
    compat_console_frontend_video_abort_pending(NULL);
    compat_console_frontend_video_dispose(&video);
    COMPAT_CONSOLE_TEST_REQUIRE(!video.pending && !video.pixels && !video.pending_validated);
    puts("PASS compat video buffer: explicit commit, cancellation, style rejection, configuration isolation and serial high-water preservation");
    return 0;
}
