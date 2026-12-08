#include "compat/include/mvdm_softpc_text_video.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

static char calls[16];
static unsigned count;
static void record(char call)
{
    if (count < sizeof(calls)) calls[count]=call;
    ++count;
}
static int copy_state(mvdm_softpc_text_video *copy)
{
    record('C');
    if (!copy) return 0;
    copy->rows=43;
    return 7;
}
static void refresh(void) { record('R'); }
static int sync_route(void) { record('S'); return 3; }
static int local_route(void) { record('L'); return 0; }
static void flush(void (*publish)(void)) { record('F'); if (publish) publish(); }
static void pause(void) { record('P'); }
static void publish_frame(void) { record('V'); }

int main(void)
{
    static const mvdm_text_video_provider provider={copy_state,refresh,sync_route,local_route,flush,pause};
    mvdm_text_video_provider replacement=provider;
    mvdm_softpc_text_video copy={0};

    CHECK(!mvdm_softpc_text_video_bind(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    replacement.pause=NULL;
    CHECK(!mvdm_softpc_text_video_bind(&replacement) && GetLastError()==ERROR_INVALID_PARAMETER);
    CHECK(mvdm_softpc_text_video_bind(&provider));
    CHECK(mvdm_softpc_text_video_bind(&provider));
    replacement=provider;
    CHECK(!mvdm_softpc_text_video_bind(&replacement) && GetLastError()==ERROR_ALREADY_INITIALIZED);

    CHECK(!mvdm_softpc_text_video_copy(NULL));
    CHECK(mvdm_softpc_text_video_copy(&copy)==7 && copy.rows==43);
    mvdm_softpc_text_video_refresh_palette();
    CHECK(mvdm_softpc_text_video_sync_route()==3);
    CHECK(!mvdm_softpc_text_video_local());
    mvdm_softpc_text_video_flush(publish_frame);
    mvdm_softpc_text_video_flush(NULL);
    mvdm_softpc_text_video_pause();
    CHECK(count==9 && !memcmp(calls,"CCRSLFVFP",9));
    return 0;
}
