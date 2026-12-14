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
static int local_route(void) { record('L'); return 0; }

int main(void)
{
    static const mvdm_text_video_provider provider={copy_state,refresh,local_route};
    mvdm_text_video_provider replacement=provider;
    mvdm_softpc_text_video copy={0};

    CHECK(!mvdm_softpc_text_video_bind(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    replacement.local=NULL;
    CHECK(!mvdm_softpc_text_video_bind(&replacement) && GetLastError()==ERROR_INVALID_PARAMETER);
    CHECK(mvdm_softpc_text_video_bind(&provider));
    CHECK(mvdm_softpc_text_video_bind(&provider));
    replacement=provider;
    CHECK(!mvdm_softpc_text_video_bind(&replacement) && GetLastError()==ERROR_ALREADY_INITIALIZED);

    CHECK(!mvdm_softpc_text_video_copy(NULL));
    CHECK(mvdm_softpc_text_video_copy(&copy)==7 && copy.rows==43);
    mvdm_softpc_text_video_refresh_palette();
    CHECK(!mvdm_softpc_text_video_local());
    CHECK(count==4 && !memcmp(calls,"CCRL",4));
    return 0;
}
