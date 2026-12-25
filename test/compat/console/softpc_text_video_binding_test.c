#include "compat/include/mvdm_softpc_text_video.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define COMPAT_CONSOLE_TEST_CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

static char compat_console_test_calls[16];
static unsigned compat_console_test_count;
static void compat_console_test_record(char call)
{
    if (compat_console_test_count < sizeof(compat_console_test_calls)) compat_console_test_calls[compat_console_test_count]=call;
    ++compat_console_test_count;
}
static int compat_console_test_copy_state(mvdm_softpc_text_video *copy)
{
    compat_console_test_record('C');
    if (!copy) return 0;
    copy->rows=43;
    return 7;
}
static void compat_console_test_refresh(void) { compat_console_test_record('R'); }
static int compat_console_test_local_route(void) { compat_console_test_record('L'); return 0; }

int main(void)
{
    static const mvdm_text_video_provider provider={compat_console_test_copy_state,compat_console_test_refresh,compat_console_test_local_route};
    mvdm_text_video_provider replacement=provider;
    mvdm_softpc_text_video copy={0};

    COMPAT_CONSOLE_TEST_CHECK(!compat_console_softpc_text_video_bind(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_softpc_text_video_bind(&provider));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_softpc_text_video_bind(&provider));
    COMPAT_CONSOLE_TEST_CHECK(!compat_console_softpc_text_video_bind(&replacement) && GetLastError()==ERROR_ALREADY_INITIALIZED);

    COMPAT_CONSOLE_TEST_CHECK(!compat_console_softpc_text_video_copy(NULL));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_softpc_text_video_copy(&copy)==7 && copy.rows==43);
    compat_console_softpc_text_video_refresh_palette();
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_count==3 && !memcmp(compat_console_test_calls,"CCR",3));
    return 0;
}
