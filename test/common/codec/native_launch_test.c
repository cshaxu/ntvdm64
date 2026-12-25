#include "common/codec/native_launch_interface.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#define COMMON_CODEC_TEST_CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); return 1; } \
} while (0)

int main(void)
{
    static const WCHAR environment[] = L"ONE=first\0TWO=second\0";
    common_codec_run16_native_start start = {0};
    VDM_NATIVE v,copy;
    start.command = L"app.exe \"two words\"";
    start.directory = L"C:\\Example";
    start.environment = environment;
    start.standard[1] = (HANDLE)(ULONG_PTR)0x1234;
    start.capabilities[0] = (HANDLE)(ULONG_PTR)0x4321;
    start.console_mask = 5;
    COMMON_CODEC_TEST_CHECK(!common_codec_native_launch_view(&v,&start) && !common_codec_native_launch_validate(&v));
    COMMON_CODEC_TEST_CHECK(!common_codec_native_launch_copy(&copy,&v) && !common_codec_native_launch_validate(&copy));
    COMMON_CODEC_TEST_CHECK(!*copy.fields[0].data && !wcscmp(copy.fields[1].data,start.command));
    COMMON_CODEC_TEST_CHECK(!wcscmp(copy.fields[2].data,start.directory) && copy.fields[3].size==ARRAYSIZE(environment));
    COMMON_CODEC_TEST_CHECK(copy.fields[3].data!=environment && !memcmp(copy.fields[3].data,environment,sizeof(environment)));
    COMMON_CODEC_TEST_CHECK(!copy.standard[0] && copy.standard[1]==0x1234 && copy.console_mask==5);
    --copy.fields[3].size;
    COMMON_CODEC_TEST_CHECK(common_codec_native_launch_validate(&copy)==ERROR_INVALID_DATA);
    common_codec_native_launch_free(&copy);
    v.fields[1].size=MAXDWORD;
    COMMON_CODEC_TEST_CHECK(common_codec_native_launch_validate(&v)==ERROR_INVALID_DATA);

    start.application = L"C:\\Example\\app.exe";
    start.environment = L"";
    COMMON_CODEC_TEST_CHECK(!common_codec_native_launch_view(&v,&start) && !common_codec_native_launch_validate(&v));
    COMMON_CODEC_TEST_CHECK(!wcscmp(v.fields[0].data,start.application) && v.fields[3].size==2);

    /* The last input WCHAR is the only readable part of an empty block. */
    {
        SYSTEM_INFO info;
        BYTE *pages;
        WCHAR *end;
        GetSystemInfo(&info);
        pages=VirtualAlloc(NULL,2*info.dwPageSize,MEM_RESERVE,PAGE_NOACCESS);
        COMMON_CODEC_TEST_CHECK(pages && VirtualAlloc(pages,info.dwPageSize,MEM_COMMIT,PAGE_READWRITE));
        end=(WCHAR *)(pages+info.dwPageSize);
        start.environment=end-1;
        COMMON_CODEC_TEST_CHECK(!common_codec_native_launch_view(&v,&start) && !common_codec_native_launch_validate(&v));
        COMMON_CODEC_TEST_CHECK(v.fields[3].size==2);
        COMMON_CODEC_TEST_CHECK(VirtualFree(pages,0,MEM_RELEASE));
        start.environment=environment;
    }

    start.console_mask = 8;
    COMMON_CODEC_TEST_CHECK(common_codec_native_launch_view(&v,&start) == ERROR_INVALID_PARAMETER);
    start.console_mask = 0;
    start.command = L"";
    COMMON_CODEC_TEST_CHECK(common_codec_native_launch_view(&v,&start) == ERROR_INVALID_PARAMETER);
    start.command = L"app.exe";
    start.directory = NULL;
    COMMON_CODEC_TEST_CHECK(common_codec_native_launch_view(&v,&start) == ERROR_INVALID_PARAMETER);
    puts("PASS native launch typed fields and ownership, empty environment and input boundaries");
    return 0;
}
