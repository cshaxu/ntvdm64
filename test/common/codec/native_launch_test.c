#include "common/codec/native_launch.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#define CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); return 1; } \
} while (0)

int main(void)
{
    static const WCHAR environment[] = L"ONE=first\0TWO=second\0";
    run16_native_start start = {0};
    VDM_NATIVE v,copy;
    start.command = L"app.exe \"two words\"";
    start.directory = L"C:\\Example";
    start.environment = environment;
    start.standard[1] = (HANDLE)(ULONG_PTR)0x1234;
    start.capabilities[0] = (HANDLE)(ULONG_PTR)0x4321;
    start.console_mask = 5;
    CHECK(!native_launch_view(&v,&start) && !native_launch_validate(&v));
    CHECK(!native_launch_copy(&copy,&v) && !native_launch_validate(&copy));
    CHECK(!*copy.fields[0].data && !wcscmp(copy.fields[1].data,start.command));
    CHECK(!wcscmp(copy.fields[2].data,start.directory) && copy.fields[3].size==ARRAYSIZE(environment));
    CHECK(copy.fields[3].data!=environment && !memcmp(copy.fields[3].data,environment,sizeof(environment)));
    CHECK(!copy.standard[0] && copy.standard[1]==0x1234 && copy.console_mask==5);
    --copy.fields[3].size;
    CHECK(native_launch_validate(&copy)==ERROR_INVALID_DATA);
    native_launch_free(&copy);
    v.fields[1].size=MAXDWORD;
    CHECK(native_launch_validate(&v)==ERROR_INVALID_DATA);

    start.application = L"C:\\Example\\app.exe";
    start.environment = L"";
    CHECK(!native_launch_view(&v,&start) && !native_launch_validate(&v));
    CHECK(!wcscmp(v.fields[0].data,start.application) && v.fields[3].size==2);

    /* The last input WCHAR is the only readable part of an empty block. */
    {
        SYSTEM_INFO info;
        BYTE *pages;
        WCHAR *end;
        GetSystemInfo(&info);
        pages=VirtualAlloc(NULL,2*info.dwPageSize,MEM_RESERVE,PAGE_NOACCESS);
        CHECK(pages && VirtualAlloc(pages,info.dwPageSize,MEM_COMMIT,PAGE_READWRITE));
        end=(WCHAR *)(pages+info.dwPageSize);
        start.environment=end-1;
        CHECK(!native_launch_view(&v,&start) && !native_launch_validate(&v));
        CHECK(v.fields[3].size==2);
        CHECK(VirtualFree(pages,0,MEM_RELEASE));
        start.environment=environment;
    }

    start.console_mask = 8;
    CHECK(native_launch_view(&v,&start) == ERROR_INVALID_PARAMETER);
    start.console_mask = 0;
    start.command = L"";
    CHECK(native_launch_view(&v,&start) == ERROR_INVALID_PARAMETER);
    start.command = L"app.exe";
    start.directory = NULL;
    CHECK(native_launch_view(&v,&start) == ERROR_INVALID_PARAMETER);
    puts("PASS native launch typed fields and ownership, empty environment and input boundaries");
    return 0;
}
